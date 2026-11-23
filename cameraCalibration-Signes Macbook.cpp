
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



bool calibrateCamera(Mat& cameraMatrix, Mat& distCoeffs) {
	// Input parameters 
	vector<vector<Point3f>> objectPoints; //3D points
	vector<vector<Point2f>> imagePoints; //corners
	Size imageSize;


	// Output parameters 

	vector<Mat> rotationVectors;
	vector<Mat> translationsVectors;

	// Other info 
	Size patternSize(8, 6); // 8 internal corners horizontally and 6 internal corners vertically
	float dimension = 26.5f;


	// Get project directory from CMake
	filesystem::path projectPath(PROJECT_DIR);

	cout << "PROJECT_DIR: " << projectPath << endl;

	// Find chessboard images
	filesystem::path chessboardPath = projectPath / "Chessboard";
	vector<String> images;

	glob((chessboardPath / "*.jpg").string(), images);


	// Going through all the images 
	for (const auto& img : images) {
		cout << "Processing: " << img << endl;

		Mat image = imread(img);

		if (image.empty()) {
			cout << "Could not load image: " << img << endl;
			continue;
		}

		imageSize = image.size();

		//Converting to B&W
		Mat grayImage;
		cvtColor(image, grayImage, COLOR_BGR2GRAY);

		vector<Point2f> corners;

		bool result = findChessboardCorners(grayImage, patternSize, corners);

		if (!result) {
			cout << "Chessboard not found!" << endl;
			continue;
		}



		// Refine detected corner locations
		TermCriteria criteria = TermCriteria(TermCriteria::EPS + TermCriteria::COUNT, 30, 0.001);
		cornerSubPix(grayImage, corners, Size(11, 11), Size(-1, -1), criteria);


		// Generating corresponding 3D points 
		vector<Point3f> points;
		for (int i = 0; i < patternSize.height; i++) {
			for (int j = 0; j < patternSize.width; j++) {
				points.emplace_back(j * dimension, i * dimension, 0.0f); // z is 0 
			}
		}


		// Store corresponding 3D and 2D points
		objectPoints.push_back(points);
		imagePoints.push_back(corners);

	}

	if (objectPoints.empty()) {
		cout << "No chessboard corners were detected!" << endl;
		return false;
	}

	double rms = calibrateCamera(objectPoints, imagePoints, imageSize, cameraMatrix, distCoeffs, rotationVectors, translationsVectors);

	// ---- Load variables needed for calibration from YAML file
	filesystem::path yamlPath = projectPath / "calibration" / "camera.yaml";

	cv::FileStorage calibrationFile(yamlPath.string(), cv::FileStorage::WRITE);
	cv::FileStorage calibrationFile(yamlPath, cv::FileStorage::WRITE);
	if (!calibrationFile.isOpened())
	{
		cerr << "Could not open calibration file!" << endl;
		return false;
	}
	else
	{
		calibrationFile << "cameraMatrix" << cameraMatrix;
		calibrationFile << "distCoeffs" << distCoeffs;
		if (cameraMatrix.empty() || distCoeffs.empty())
		{
			cerr << "Calibration parameters are unavailable" << endl;
		}
		calibrationFile.release();
		
	}
	


	return true;


}
