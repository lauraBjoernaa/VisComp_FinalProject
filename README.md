# C.A.R.D.S - Cards in Augmented Reality with Displaying of Suits
This is an augmented reality application that with the use of C++, OpenCV and OpenGL, to track playing cards on the camera feed and display the corresponding suits as 3D.

The aim is to detect the cards shown to the camera, in addition to recognising its suit, number and location, and use this information to render 3D suits ontop of the real suits.
## About C.A.R.D.S
- The application calibrates the webcam and determines its intrinsic parameters using a chessboard, to estimate the camera matrix and the distortion coefficients. The chessboard is found through ```findChessboardCorners()```, and is then calibrated with ```calibrateCamera()```.

- It then finds and describes image features on reference images of the playing cards (a planar target) and the live webcam image which are used to matched the card shown on the camera. In addition to this, contours are found for each playing card target image, which are used to define which suit the card is, its number and the location of the suits on the card. 

- When a card has been matched, it undergoes pose estimation using ```findHomography()```, ```solvePnPRansac()``` and ```solvePnP()```, which results in the rotation vector ```(rvec)``` and transformation vector ```(tvec)```.

- To render the suits ontop of the cards, the 3D mesh of the 3D suits which have been made in Blender gets loaded through ```loadOBJ()```, giving the ```vertices``` and ```normals``` of the figure. These each get a ```vertexShader``` and ```fragmentShader``` attached through their ```shadingapplication```, aswell as getting bound to the ```VAO``` of their corresponding suit. Lastly their location is decided by the ```Model-View```- and ```Projection``` matrices, where the ```Projection``` matrix is based on the intrinsic camera matrix. 

- A quad is used to render in the camera feed as a texture, using texture coordinates on the quads, afterwhich the 3D suits get rendered ontop to finish the augmentation.

## Required libraries and dependencies

- Minimum version 3.10 of CMake

| Library | Purpose |
| :--- | :--- |
| OpenGL | Does the rendering. |
| GLFW | Creates the window and OpenGL context, handles input and events. |
| glad | Loads OpenGL function pointers. |
| Opencv | Captures the camera feed, tracks targets and calculates pose estimation. |

## Things to know before running
- When downloading the application, there are pre-existing pictures used for camera calibration. Modern cameras have fairly similar parameters, but may still differ. For this reason, to have the best experience using C.A.R.D.S, you need to print ```Chessboard calibration pattern.pdf``` on A4. Take approximately 15-30 picture from varying angles and distances, saving them as ```.jpg``` and pasting them into the folder ```Chessboard```. Each square on the printed chessboard should be ~26.5 mm, but if that's not the case, go into ```cameraCalibration.cpp``` and change the value of ```dimension``` to the correct mm.

- The camera calibration parameters are fetched from the YAML file in the folder "calibration".

- The application uses a specific set of playing cards from Storcenter Nord. If these are in your belonging, you're ready to go. The specific scanned cards are visible in the folder ```Cards```. <br> 
If you do NOT have the Storcenter Nord cards. Scan the cards you want to use, crop the image so there is no padding and insert them individually into the folder ```Cards``` as ```card_[number].png```. For an optimal result, pass the red cards through an editing software to make them black and white (Can be done through grayscale -> upping contrast). 


## Instructions for building and running the application

### Windows (Visual Studio)
1. In Visual Studio with the project folder open, select ```x64 Release``` and ```intro.exe```
2. Go to Build -> Build ALL (Ctrl+Shift+B)
3. Click run up at the middle of the toolbar to execute the application.

### MacOS (Visual Studio Code)

1. When located in the VisComp_FinalProject folder, hit (Cmd + Shift + P) and choose `CMake: Select Variant` and choose `Release`
2. Hit (Cmd + Shift + P) again, select `CMake: Build Target` and choose INTRO: EXECUTABLE
3. Open the terminal and type `./build/Intro` to run the application 
(You might have to click and drag the window a little bit to the side to make the camera frame dimensions look better)




## How to use/test the application
After having pressed run, the application does the calibrations and prepares itself for use. Once the window shows your camera feed, simply put the desired card, facing towards the camera, within the camera frame, afterwhich the 3D suits will appear. 

Multiple cards can be used at the same time, even while partially occluding each other. Be aware that red cards have a harder time being detected due to the low weight of red in grayscale conversion.