/*
 * Include standard headers
 */

#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include <iostream> //std::
#include <opencv2/calib3d.hpp> //calibrate camera 
#include <filesystem>

 /*
  *Include OpenCV
  */
#include <opencv2/opencv.hpp> 
#include <opencv2/videoio.hpp>
#include <opencv2/highgui.hpp>
using namespace cv;
using namespace std;

Mat poseImage; //for coordinate image


bool features(const float physicalWidth, const float physicalHeight) {

	//Loads the target image for the tracking -----------------------------------------------------------------------
	cv::Mat cameraMatrix; // OBS: focal lengths measured in pixels (NOT mm)
	cv::Mat distCoeffs;

	string yamlPath = string(PROJECT_DIR) + "/calibration/camera.yaml";
	cv::FileStorage calibrationFile(yamlPath, cv::FileStorage::READ);
	if (!calibrationFile.isOpened())
	{
		std::cerr << "Could not open calibration file!" << std::endl;
		return false;
	}

	calibrationFile["cameraMatrix"] >> cameraMatrix;
	calibrationFile["distCoeffs"] >> distCoeffs;

	if (cameraMatrix.empty() || distCoeffs.empty())
	{
		std::cerr << "Calibration parameters are unavailable" << std::endl;
	}
	calibrationFile.release();
	if (cameraMatrix.empty() || distCoeffs.empty()) {
		cerr << "Calibration parameters are empty!" << endl;
		return false;
	}
	std::cout << "Calibration parameters loaded! \n" << std::endl;
	std::cout << "Camera matrix: \n" << cameraMatrix << std::endl;


	// loading the cards 

	// Get project directory from CMake
	filesystem::path projectPath(PROJECT_DIR);

	cout << "PROJECT_DIR: " << projectPath << endl;
	// Find chessboard images
	filesystem::path cardPath = projectPath / "Cards";
	vector<String> images;

	glob((cardPath / "*.png").string(), images);


	//creates sift, with 2000 maximum features
	auto sift = cv::SIFT::create(4000, 3, 0.04, 10, 1.6);
	// Going through all the images 
	int i = 0;

	float imageWidth;
	float imageHeight;
	float scaleX;
	float scaleY;

	vector<vector<KeyPoint>> kps1;
	vector<Mat> desc1;


	for (const auto& img : images) {
		cout << "Processing: " << img << endl;

		Mat targetImg = imread(img, IMREAD_GRAYSCALE);

		if (targetImg.empty()) {
			cout << "Could not load target image!" << endl;
			cout << img << endl;
			return false;
		}

		// Checks the size of the traget image, and computes the scale based on it
		// Only calculate the scale for one of the cards
		if (i == 0) {
			imageWidth = targetImg.cols;
			imageHeight = targetImg.rows;
			cout << "\n imageWidth: " << imageWidth << endl;
			cout << "\n imageHeight: " << imageHeight << endl;

			scaleX = physicalWidth / imageWidth;
			scaleY = physicalHeight / imageHeight;
		}
				
		//we use sift to find the features in the target image
		vector<KeyPoint> keypoints;
		Mat descriptors;
		sift->detectAndCompute(targetImg, noArray(), keypoints, descriptors);
		kps1.push_back(keypoints);
		desc1.push_back(descriptors);

		i++;
	}


	//starts the video capture
	VideoCapture cap(0);
	Mat frame;

	if (!cap.isOpened()) {
		cerr << "error: couldn't open camera";
		return false;
	}

	
	//creating our matcher
	auto matcher = BFMatcher::create(NORM_L2, false);

	Mat grayFrame;
	//Starts the camera feed loop
	while (true) {
		cap >> frame;
		if (frame.empty()) {
			cerr << "error: frame is empty" << endl;
			continue;
		}
		vector<KeyPoint> kps2;
		Mat desc2;
		//Convert the camera to grayscale
		cvtColor(frame, grayFrame, COLOR_BGR2GRAY);

		//detects features in the camera feed
		sift->detectAndCompute(grayFrame, noArray(), kps2, desc2);

		for (int i = 0; i < images.size(); i++) {
			if (desc1[i].rows < 2 || desc2.rows < 2) {
				if (waitKey(1) == 27)break;
				continue;
			}

			// We match the desciptions of the features from the target image and the camera feed
			vector<vector<DMatch>> knnMatches;
			matcher->knnMatch(desc1[i], desc2, knnMatches, 2);

			vector<DMatch> goodMatches;
			vector<Point2f> srcPts, destPts;

			// finding good matches with k-nearest neighbour
			for (const auto& m : knnMatches) {
				if (m.size() >= 2 && m[0].distance < 0.7f * m[1].distance) {
					goodMatches.push_back(m[0]);
					srcPts.push_back(kps1[i][m[0].queryIdx].pt);
					destPts.push_back(kps2[m[0].trainIdx].pt);
				}
			}
			//cout << "Good matches: " << goodMatches.size() << "\n";


			if (srcPts.size() >= 6) { //Ensures we've gotten a sufficient amount of good match points to run the program
				Mat H;
				vector<uchar> inlierMask;
				// finds the homography between the targetObject and current frame
				H = findHomography(srcPts, destPts, RANSAC, 3.0, inlierMask);

				
				if (H.empty() || inlierMask.empty())
					continue;

				

				vector<Point2f> inlierSrc, inlierDest;
				for (size_t k = 0; k < inlierMask.size(); k++) {
					if (inlierMask[k])
					{
						inlierSrc.push_back(srcPts[k]);
						inlierDest.push_back(destPts[k]);
					}
				}

				if (inlierSrc.size() >= 6) {
					// estimate the pose (rvec,tvec)
					vector<Point3f> objPts;
					for (const auto& p : inlierSrc) {
						objPts.emplace_back(p.x * scaleX, p.y * scaleY, 0.0f);
					}


					//robustly finding 3D-2D inliers from the original matches
					vector<int> inliers;
					Mat rvec, tvec;
					bool ok = solvePnPRansac(
						objPts, inlierDest,
						cameraMatrix, distCoeffs,
						rvec, tvec,
						false, 200, 4.0f, 0.99, inliers, SOLVEPNP_ITERATIVE);

					//refining on inliers only
					if (!ok || inliers.size() < 12) {
						imshow("Pose Estimation", frame);
						if (waitKey(1) == 27) break;
						continue;
					}

					// drawing the box around the card 
					std::vector<cv::Point2f> refCorners = {
						{0.0f, 0.0f},
						{static_cast<float>(imageWidth - 1), 0.0f},
						{static_cast<float>(imageWidth - 1),
						static_cast<float>(imageHeight - 1)},
						{0.0f, static_cast<float>(imageHeight - 1)}
					};

					std::vector<cv::Point2f> camCorners;
					cv::perspectiveTransform(refCorners, camCorners, H);

					for (int i = 0; i < 4; ++i) {
						cv::line(
							frame,
							camCorners[i],
							camCorners[(i + 1) % 4],
							cv::Scalar(0, 255, 255), // Yellow
							5
						);
					}

					vector<Point3f> inlierObj;
					vector<Point2f> inlierImg;
					for (int idx : inliers) {
						inlierObj.push_back(objPts[idx]);
						inlierImg.push_back(inlierDest[idx]);
					}

					solvePnP(inlierObj, inlierImg,
						cameraMatrix, distCoeffs,
						rvec, tvec,
						true, SOLVEPNP_ITERATIVE);



					//projecting 3d coordinate axis onto the target
					vector<Point3f> axisPts = {
						Point3f(0,0,0), //origo
						Point3f(2,0,0),
						Point3f(0,2,0),
						Point3f(0,0,-2)
					};

					vector<Point2f> imgAxis;
					projectPoints(axisPts, rvec, tvec, cameraMatrix, distCoeffs, imgAxis);


					//And drawing the lines of the system onto the target
					line(frame, imgAxis[0], imgAxis[1], Scalar(0, 0, 255), 3); //x
					line(frame, imgAxis[0], imgAxis[2], Scalar(0, 255, 0), 3); //y
					line(frame, imgAxis[0], imgAxis[3], Scalar(255, 0, 0), 3); //z

				}
			}

			imshow("Pose Estimation", frame);


			
		}

		if (waitKey(1) == 27) {
			break;
		}
	}
	cap.release();
	destroyAllWindows();

	return true;
}