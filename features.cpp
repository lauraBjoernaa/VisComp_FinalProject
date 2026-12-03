/*
Include standard headers
*/
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include <iostream>			   //std::
#include <opencv2/calib3d.hpp> //calibrate camera
#include <filesystem>
// #include <types.hpp> //Using for moments
/*
 *Include OpenCV
 */
#include <opencv2/opencv.hpp>
#include <opencv2/videoio.hpp>
#include <opencv2/highgui.hpp>
using namespace cv;
using namespace std;

Mat poseImage; // for coordinate image

struct TrackerData
{
	// keeping some values so we can keep using them
	Mat cameraMatrix; // OBS: focal lengths measured in pixels (NOT mm)
	Mat distCoeffs;
	Ptr<SIFT> sift;
	Ptr<BFMatcher> matcher;

	vector<vector<KeyPoint>> cardkps;
	vector<Mat> cardDesc;
	std::vector<cv::Size> cardSizes;
	vector<vector<Point2f>> allContourCenters;
	vector<int> symbolOfSpecificCard;

	// Previous orientation 
	vector<vector<Point2f>> prevCorners; 
	vector<bool> hasPrevCorners; 

};

/* At initialization (which we perform once), we take each reference image,
detect the contours and store the centers (x,y) of each contour
Later at runtime, we recognize the card, estimate the pose and render 3D suits a5 stored (x,y) positions
*/

bool initFeatures(TrackerData &tracker)
{
	// Loads the target images/cards for the tracking -----------------------------------------------------------------------
	string yamlPath = string(PROJECT_DIR) + "/calibration/camera.yaml";
	FileStorage calibrationFile(yamlPath, FileStorage::READ);
	if (!calibrationFile.isOpened())
	{
		std::cerr << "Could not open calibration file!" << std::endl;
		return false;
	}

	calibrationFile["cameraMatrix"] >> tracker.cameraMatrix;
	calibrationFile["distCoeffs"] >> tracker.distCoeffs;
	calibrationFile.release();

	if (tracker.cameraMatrix.empty() || tracker.distCoeffs.empty())
	{
		std::cerr << "Calibration parameters are unavailable" << std::endl;
	}

	calibrationFile.release();
	if (tracker.cameraMatrix.empty() || tracker.distCoeffs.empty())
	{
		cerr << "Calibration parameters are empty!" << endl;
		return false;
	}

	std::cout << "Calibration parameters loaded! \n"
			  << std::endl;
	std::cout << "Camera matrix: \n"
			  << tracker.cameraMatrix << std::endl;

	// Find contoures of just the figures
	// Get project directory from CMake

	filesystem::path projectPath(PROJECT_DIR);
	filesystem::path figurePath = projectPath / "Figures";
	vector<String> symbols;
	glob((figurePath / "*.png").string(), symbols);
	vector<vector<Point>> symbolContours;
	/* for (const auto &sym : symbols)
	{
		Mat symImg = imread(sym, IMREAD_GRAYSCALE);
		Mat binary;
		vector<vector<Point>> outputSym;
		threshold(symImg, binary, 127, 255, THRESH_BINARY_INV);
		findContours(binary, outputSym, RETR_LIST, CHAIN_APPROX_SIMPLE);
		symbolContours.emplace_back(outputSym[0]);
	} */
	for (const auto &sym : symbols)
	{
		Mat symImg = imread(sym, IMREAD_GRAYSCALE);
		Mat binary;
		vector<vector<Point>> outputSym;

		threshold(symImg, binary, 127, 255, THRESH_BINARY_INV);
		findContours(binary, outputSym, RETR_LIST, CHAIN_APPROX_SIMPLE);

		if (outputSym.empty())
		{
			cerr << "No contours found in: " << sym << endl;
			return false;
		}

		symbolContours.emplace_back(outputSym[0]);

		// ---- DEBUG VISUALIZATION ----

		/*
		Mat debugImg = Mat::zeros(symImg.size(), CV_8UC3);
				
		drawContours(
			debugImg,
			outputSym,
			0,
			Scalar(0, 255, 0),
			FILLED);

		cout << "Symbol: " << sym << endl;
		cout << "Number of contours: " << outputSym.size() << endl;
		cout << "Selected contour area: "
			 << contourArea(outputSym[0]) << endl;

		imshow("Original symbol", symImg);
		imshow("After thresholding", binary);
		imshow("Contour used in matchShapes", debugImg);

		waitKey(0);
		*/
	}

	destroyAllWindows();

	// creates sift, with 2000 maximum features
	tracker.sift = SIFT::create(2000, 3, 0.04, 10, 1.6);
	// creating our matcher
	tracker.matcher = BFMatcher::create(NORM_L2, false);

	// loading the cards -----------------------------------------------------------------------------
	// Find card images
	filesystem::path cardPath = projectPath / "Cards";
	vector<String> images;
	glob((cardPath / "*.png").string(), images);
	for (const auto &img : images)
	{
		cout << "Processing: " << img << endl;
		Mat targetImg = imread(img, IMREAD_GRAYSCALE);
		if (targetImg.empty())
		{
			cout << "Could not load target image!" << endl;
			cout << img << endl;
			return false;
		}

		// --- DRAW CONTOURS OF SHAPES IN CARDS
		// we use sift to find the features in the target image
		vector<KeyPoint> keypoints;
		Mat descriptors;
		tracker.sift->detectAndCompute(targetImg, noArray(), keypoints, descriptors);
		tracker.cardkps.push_back(keypoints);
		tracker.cardDesc.push_back(descriptors);
		tracker.cardSizes.push_back(targetImg.size());

		// ---- Image BoW: Detect the shapes/contours of the figures ----
		Mat contourImg = imread(img, IMREAD_COLOR);
		Mat binary;

		// we invert the threshold, because findContours expects a dark background and light foreground objects
		vector<vector<Point>> contours_output;
		threshold(targetImg, binary, 127, 255, THRESH_BINARY_INV);
		findContours(binary, contours_output, RETR_LIST, CHAIN_APPROX_SIMPLE); // RETR_EXTERNAL (creates hierarchy if there are nested figures in figures)
		double MaxAreaContour = 500000.0;
		double MinAreaContour = 14000.0;
		vector<Point2f> contourCenters;
		double bestResult = 10000;
		int symbolResult;
		for (int i = 0; i < contours_output.size(); i++)
		{
			double areaContour = cv::contourArea(contours_output[i]);
			cout << "Contour" << i << ": " << areaContour << endl;
			Rect bounds = boundingRect(contours_output[i]);
			bool isBorder = bounds.width > 0.9 * targetImg.cols || bounds.height > 0.9 * targetImg.rows;
			if (areaContour < MaxAreaContour && areaContour > MinAreaContour && !isBorder)
			{
				// Matching the symbols with the symbols on the cards to give it the correct figure
				// Defining the type of symbol on the card - by finding the lowest score of the four outputs
				for (int a = 0; a < symbolContours.size(); ++a)
				{
					double resultOfMatch = cv::matchShapes(symbolContours[a], contours_output[i], CONTOURS_MATCH_I1, 0);
					if (resultOfMatch < bestResult)
					{
						bestResult = resultOfMatch;
						symbolResult = a;
					}
				}

				// Finding the center of the contours \o/
				Moments M = moments(contours_output[i]);
				float cx, cy;

				if (M.m00 != 0)
				{
					cx = M.m10 / M.m00;
					cy = M.m01 / M.m00;
					contourCenters.emplace_back(cx, cy);
					Point center_point = Point(cx, cy);
					cv::circle(contourImg, center_point, 10, cv::Scalar(0, 0, 255), -1);
				}

				drawContours(contourImg,
							 contours_output,
							 i,
							 cv::Scalar(0, 0, 255),
							 5, // thickness
							 LINE_8,
							 cv::noArray(),
							 1, // max level
							 cv::Point(0, 0));
			}
		} // at this point we've drawn the contours around the figures in the middle of the cards and we calculated the center and save those in the struct
		tracker.symbolOfSpecificCard.push_back(symbolResult);
		tracker.allContourCenters.push_back(contourCenters);
	}

	for (int t = 0; t < tracker.symbolOfSpecificCard.size(); t++)
	{
		cout << "the symbols of the card " << t << ": " << tracker.symbolOfSpecificCard[t] << endl;
	}

	// Saving the orientation in the struct 
	tracker.prevCorners.resize(tracker.cardDesc.size());

	tracker.hasPrevCorners.assign(tracker.cardDesc.size(), false);

	return !tracker.cardDesc.empty();
}

vector<int> featureMatcher(Mat &frame, const float physicalWidth, const float physicalHeight, vector<Mat> &out_rvec, vector<Mat> &out_tvec, TrackerData &tracker)
{
	vector<int> detectedCard;
	if (frame.empty())
	{
		cout << "frame empty in feature matcher ono" << endl;
		return detectedCard;
	}
	Mat grayFrame;

	// Starts the camera feed loop
	// Convert the camera to grayscale
	cvtColor(frame, grayFrame, COLOR_BGR2GRAY);

	// detects features in the camera feed
	vector<KeyPoint> frameKps;

	Mat frameDesc;
	tracker.sift->detectAndCompute(grayFrame, noArray(), frameKps, frameDesc);
	if (frameDesc.rows < 2)
		return detectedCard;
	for (int i = 0; i < tracker.cardDesc.size(); i++)
	{
		if (tracker.cardDesc[i].rows < 2)
			continue;
		// We match the desciptions of the features from the target image and the camera feed
		vector<vector<DMatch>> knnMatches;
		tracker.matcher->knnMatch(tracker.cardDesc[i], frameDesc, knnMatches, 2);
		vector<Point2f> srcPts, destPts;
		// finding good matches with k-nearest neighbour
		for (const auto &m : knnMatches)
		{
			if (m.size() >= 2 && m[0].distance < 0.7f * m[1].distance)
			{
				srcPts.push_back(tracker.cardkps[i][m[0].queryIdx].pt);
				destPts.push_back(frameKps[m[0].trainIdx].pt);
			}
		}

		if (srcPts.size() < 6)
			continue; // Ensures we've gotten a sufficient amount of good match points to run the program
		Mat H;
		vector<uchar> inlierMask;
		// finds the homography between the targetObject and current frame
		H = findHomography(srcPts, destPts, RANSAC, 3.0, inlierMask);
		if (H.empty() || inlierMask.empty())
			continue;
		vector<Point2f> inlierSrc, inlierDest;
		for (size_t k = 0; k < inlierMask.size(); k++)
		{
			if (inlierMask[k])
			{
				inlierSrc.push_back(srcPts[k]);
				inlierDest.push_back(destPts[k]);
			}
		}

		if (inlierSrc.size() < 6)
			continue;

		// estimate the pose (rvec,tvec)
		float imageWidth = static_cast<float>(tracker.cardSizes[i].width);
		float imageHeight = static_cast<float>(tracker.cardSizes[i].height);
		float scaleX = physicalWidth / imageWidth;
		float scaleY = physicalHeight / imageHeight;

		// Correcting the flipping Homography 
		bool flipped = false;
		// drawing the box around the card

		std::vector<cv::Point2f> refCorners = {
			{0.0f, 0.0f},
			{imageWidth - 1, 0.0f},
			{imageWidth - 1, imageHeight - 1},
			{0.0f, imageHeight - 1} };

		std::vector<cv::Point2f> cardCorners;
		cv::perspectiveTransform(refCorners, cardCorners, H);

		if (tracker.hasPrevCorners[i]) {
			double normalError = 0.0;
			double flippedError = 0.0; 


			for (int j = 0; j < 4; j++) {
				Point2f normalDiff = cardCorners[j] - tracker.prevCorners[i][j]; 
				Point2f flippedDiff = cardCorners[(j + 2) % 4] - tracker.prevCorners[i][j];

				normalError += normalDiff.dot(normalDiff);
				flippedError += flippedDiff.dot(flippedDiff);

			}

			flipped = flippedError < normalError; 

		}

		if (flipped) {
			Mat S = (Mat_<double>(3, 3) << -1.0, 0.0, imageWidth - 1,
											0.0, -1.0, imageHeight - 1,
											0.0, 0.0, 1.0);

			// Correct H 
			H = H * S; 

			for (Point2f& p : inlierSrc) {
				p.x = imageWidth - 1 - p.x; 
				p.y = imageHeight - 1 - p.y;
			}

			perspectiveTransform(refCorners, cardCorners, H);
		}

		

		vector<Point3f> objPts;

		for (const auto &p : inlierSrc)
		{
			objPts.emplace_back(p.x * scaleX, p.y * scaleY, 0.0f);
		}

		// robustly finding 3D-2D inliers from the original matches
		vector<int> inliers;
		Mat rvec, tvec;
		bool ok = solvePnPRansac(
			objPts, inlierDest,
			tracker.cameraMatrix, tracker.distCoeffs,
			rvec, tvec,
			false, 400, 4.0f, 0.99, inliers, SOLVEPNP_ITERATIVE); 
		// refining on inliers only
		if (!ok || inliers.size() < 6) // before 12
			continue;
		

		// CHAT 

		

		// 1. Reject tiny false blobs (like the 5-pixel smear on the sleeve/wrist)
		double area = cv::contourArea(cardCorners);
		if (area < 3000.0)
			continue;

		// 2. Reject self-intersecting / twisted bow-tie quads
		if (!cv::isContourConvex(cardCorners))
			continue;

		// 3. Reject impossible aspect ratios (a real 5.5 x 8.5 cm card is ~1.54; allow perspective tilt)
		cv::RotatedRect minRect = cv::minAreaRect(cardCorners);
		float w = minRect.size.width;
		float h = minRect.size.height;
		if (w <= 0.0f || h <= 0.0f)
			continue;

		float aspect = std::max(w, h) / std::min(w, h);
		if (aspect < 1.15f || aspect > 2.2f)
			continue;

		// 4. Reject quads that shoot way outside the camera frame
		bool outOfBounds = false;
		for (const auto& pt : cardCorners)
		{
			if (pt.x < -frame.cols * 0.25f || pt.x > frame.cols * 1.25f ||
				pt.y < -frame.rows * 0.25f || pt.y > frame.rows * 1.25f)
			{
				outOfBounds = true;
				break;
			}
		}
		if (outOfBounds)
			continue;
		// CHAT



		for (int j = 0; j < 4; ++j)
		{
			cv::line(
				frame,
				cardCorners[j],
				cardCorners[(j + 1) % 4],
				cv::Scalar(0, 255, 255), // Yellow
				5);
		}

		vector<Point3f> inlierObj;
		vector<Point2f> inlierImg;
		for (int idx : inliers)
		{
			inlierObj.push_back(objPts[idx]);
			inlierImg.push_back(inlierDest[idx]);
		}

		solvePnP(inlierObj, inlierImg,
				 tracker.cameraMatrix, tracker.distCoeffs,
				 rvec, tvec,
				 true, SOLVEPNP_ITERATIVE);


		tracker.prevCorners[i] = cardCorners;
		tracker.hasPrevCorners[i] = true;

		// cout << "rvec: \n" << rvec << endl;
		// cout << "tvec: \n" << tvec << endl;
		out_rvec.push_back(rvec);
		out_tvec.push_back(tvec);
		detectedCard.push_back(i);
	}
	return detectedCard;
}