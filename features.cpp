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

struct TrackerData {
	//keeping some values so we can keep using them
	Mat cameraMatrix; // OBS: focal lengths measured in pixels (NOT mm)
	Mat distCoeffs;
	Ptr<SIFT> sift;
	Ptr<BFMatcher> matcher;

	vector<vector<KeyPoint>> cardkps;
	vector<Mat> cardDesc;
	std::vector<cv::Size> cardSizes;
};


bool initFeatures(TrackerData& tracker) {
	//Loads the target image for the tracking -----------------------------------------------------------------------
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
	if (tracker.cameraMatrix.empty() || tracker.distCoeffs.empty()) {
		cerr << "Calibration parameters are empty!" << endl;
		return false;
	}
	std::cout << "Calibration parameters loaded! \n" << std::endl;
	std::cout << "Camera matrix: \n" << tracker.cameraMatrix << std::endl;


	//creates sift, with 2000 maximum features
	tracker.sift = SIFT::create(2000, 3, 0.04, 10, 1.6);
	//creating our matcher
	tracker.matcher = BFMatcher::create(NORM_L2, false);

	// loading the cards -----------------------------------------------------------------------------
	// Get project directory from CMake
	filesystem::path projectPath(PROJECT_DIR);

	// Find card images
	filesystem::path cardPath = projectPath / "Cards";
	vector<String> images;

	glob((cardPath / "*.png").string(), images);
	for (const auto& img : images) {
		cout << "Processing: " << img << endl;
		Mat targetImg = imread(img, IMREAD_GRAYSCALE);

		if (targetImg.empty()) {
			cout << "Could not load target image!" << endl;
			cout << img << endl;
			return false;
		}

		//we use sift to find the features in the target image
		vector<KeyPoint> keypoints;
		Mat descriptors;
		tracker.sift->detectAndCompute(targetImg, noArray(), keypoints, descriptors);
		tracker.cardkps.push_back(keypoints);
		tracker.cardDesc.push_back(descriptors);
		tracker.cardSizes.push_back(targetImg.size());
	}
	return !tracker.cardDesc.empty();
}

int featureMatcher(Mat& frame, const float physicalWidth, const float physicalHeight, vector<Mat> &out_rvec, vector<Mat> &out_tvec, TrackerData& tracker) {
	int detectedCount = 0;
	if (frame.empty()) {
		cout << "frame empty in feature matcher ono" << endl;
		return detectedCount;
	}
	Mat grayFrame;
	//Starts the camera feed loop

	//Convert the camera to grayscale
	cvtColor(frame, grayFrame, COLOR_BGR2GRAY);

	//detects features in the camera feed
	vector<KeyPoint> frameKps;
	Mat frameDesc;
	tracker.sift->detectAndCompute(grayFrame, noArray(), frameKps, frameDesc);
	if (frameDesc.rows < 2) return detectedCount;

	for (int i = 0; i < tracker.cardDesc.size(); i++) {
		if (tracker.cardDesc[i].rows < 2) continue;
		// We match the desciptions of the features from the target image and the camera feed
		vector<vector<DMatch>> knnMatches;
		tracker.matcher->knnMatch(tracker.cardDesc[i], frameDesc, knnMatches, 2);

		vector<Point2f> srcPts, destPts;

		// finding good matches with k-nearest neighbour
		for (const auto& m : knnMatches) {
			if (m.size() >= 2 && m[0].distance < 0.7f * m[1].distance) {
				srcPts.push_back(tracker.cardkps[i][m[0].queryIdx].pt);
				destPts.push_back(frameKps[m[0].trainIdx].pt);
			}
		}

		if (srcPts.size() < 6) continue;//Ensures we've gotten a sufficient amount of good match points to run the program
		Mat H;
		vector<uchar> inlierMask;
		// finds the homography between the targetObject and current frame
		H = findHomography(srcPts, destPts, RANSAC, 3.0, inlierMask);


		if (H.empty() || inlierMask.empty()) continue;



		vector<Point2f> inlierSrc, inlierDest;
		for (size_t k = 0; k < inlierMask.size(); k++) {
			if (inlierMask[k])
			{
				inlierSrc.push_back(srcPts[k]);
				inlierDest.push_back(destPts[k]);
			}
		}

		if (inlierSrc.size() < 6) continue;
		// estimate the pose (rvec,tvec)
		
		float imageWidth = static_cast<float>(tracker.cardSizes[i].width);
		float imageHeight = static_cast<float>(tracker.cardSizes[i].height);
		float scaleX = physicalWidth / imageWidth;
		float scaleY = physicalHeight / imageHeight;

		vector<Point3f> objPts;
		for (const auto& p : inlierSrc) {
			objPts.emplace_back(p.x * scaleX, p.y * scaleY, 0.0f);
		}


		//robustly finding 3D-2D inliers from the original matches
		vector<int> inliers;
		Mat rvec, tvec;
		bool ok = solvePnPRansac(
			objPts, inlierDest,
			tracker.cameraMatrix, tracker.distCoeffs,
			rvec, tvec,
			false, 200, 4.0f, 0.99, inliers, SOLVEPNP_ITERATIVE);

		//refining on inliers only
		if (!ok || inliers.size() < 12) continue;
	
		// drawing the box around the card 
		std::vector<cv::Point2f> refCorners = {
			{0.0f, 0.0f},
			{imageWidth - 1, 0.0f},
			{imageWidth - 1,imageHeight - 1},
			{0.0f, imageHeight - 1}
		};

		std::vector<cv::Point2f> camCorners;
		cv::perspectiveTransform(refCorners, camCorners, H);

		for (int j = 0; j < 4; ++j) {
			cv::line(
				frame,
				camCorners[j],
				camCorners[(j + 1) % 4],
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
			tracker.cameraMatrix, tracker.distCoeffs,
			rvec, tvec,
			true, SOLVEPNP_ITERATIVE);
		//cout << "rvec: \n" << rvec << endl;
		//cout << "tvec: \n" << tvec << endl;
		out_rvec.push_back(rvec);
		out_tvec.push_back(tvec);
		detectedCount++;
	}
	return detectedCount;
}