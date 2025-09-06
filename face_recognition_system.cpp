#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/objdetect.hpp>
#include <opencv2/opencv.hpp>
#include <opencv2/face.hpp>
#include <chrono>
#include <filesystem>
#include <iostream>

using namespace std;
using namespace cv;
using namespace filesystem;
using namespace cv::face;

int main()
{
    system("cls");
    int option;
    menu:
    cout << "Choose your option: " << endl;
    cout << "1 --- Simple Face Detection" << endl;
    cout << "2 ---  Capture the Frames for Training of your Model" << endl;
    cout << "3 --- Train Your Model" << endl;
    cout << "4 --- For Recognition of your Face" << endl;
    cin >> option;

    switch (option) {
    case 1:
    {
        CascadeClassifier faceCascade;
        // Add error handling for cascade loading
        if (!faceCascade.load("Resources/haarcascade_frontalface_alt.xml")) {
            cout << "Error: Could not load face cascade file!" << endl;
            goto menu;
        }

        Mat img;
        vector<Rect> faces;
        VideoCapture cap(0);
        
        // Check if camera opened successfully
        if (!cap.isOpened()) {
            cout << "Error: Could not open camera!" << endl;
            goto menu;
        }
        
        // Improved resolution
        cap.set(CAP_PROP_FRAME_WIDTH, 640);
        cap.set(CAP_PROP_FRAME_HEIGHT, 480);
        cap.set(CAP_PROP_FPS, 10);

        while (true)
        {
            cap.read(img);
            if (img.empty()) break;
            
            faceCascade.detectMultiScale(img, faces);
            for (int i = 0; i < faces.size(); i++)
            {
                rectangle(img, faces[i].tl(), faces[i].br(), Scalar(34, 0, 255), 3);
            }
            system("cls");
            imshow("Webcam Image", img);
            if (waitKey(1) == 27)
            {
                break;
            }
        }
        cap.release();
        destroyAllWindows();
        goto menu;
        break;
    }
    case 2:
    {
        VideoCapture cap(0);
        
        // Check if camera opened successfully
        if (!cap.isOpened()) {
            cout << "Error: Could not open camera!" << endl;
            goto menu;
        }
        
        // Improved resolution
        cap.set(CAP_PROP_FRAME_WIDTH, 640);
        cap.set(CAP_PROP_FRAME_HEIGHT, 480);

        // Load cascade for face detection during capture
        CascadeClassifier faceCascade;
        if (!faceCascade.load("Resources/haarcascade_frontalface_alt.xml")) {
            cout << "Error: Could not load face cascade file!" << endl;
            cap.release();
            goto menu;
        }

        this_thread::sleep_for(chrono::milliseconds(1000));

        string folder_path = "DataSet/Person1/";
        create_directory(folder_path);

        cout << "Starting capture... Please position your face properly!" << endl;
        
        // It will take 30 pictures of you! For better recognition. So, show some patience.
        for (int i = 1; i <= 30; i++)
        {
            Mat img, grayimg;
            cap.read(img);
            
            if (img.empty()) {
                cout << "Failed to capture image " << i << ", skipping..." << endl;
                continue;
            }

            cvtColor(img, grayimg, COLOR_BGR2GRAY);
            
            // Detect faces before saving
            vector<Rect> faces;
            faceCascade.detectMultiScale(grayimg, faces);
            
            if (!faces.empty()) {
                // Save the detected face region (crop the first detected face)
                Mat faceROI = grayimg(faces[0]);
                string filename = folder_path + "image" + to_string(i) + ".jpg";
                imwrite(filename, faceROI);
                
                cout << "Captured image " << i << "/30" << endl;
                
                // Show the captured face
                rectangle(img, faces[0], Scalar(0, 255, 0), 2);
                putText(img, "Face Captured: " + to_string(i) + "/30", 
                       Point(10, 30), FONT_HERSHEY_SIMPLEX, 0.7, Scalar(0, 255, 0), 2);
            } else {
                cout << "No face detected in image " << i << ", retrying..." << endl;
                i--; // Retry this capture
            }

            imshow("Webcam", img);
            waitKey(1000);
        }

        cap.release();
        destroyAllWindows();
        cout << "Capture completed successfully!" << endl;
        goto menu;
        break;
    }
    case 3:
    {
        string person_path = "DataSet/Person1/";

        // Check if directory exists
        if (!exists(person_path)) {
            cout << "Error: Training data directory not found!" << endl;
            goto menu;
        }

        vector<Mat> images;
        vector<int> labels;
        int label = 0;
        int successful_loads = 0;

        for (int i = 1; i <= 30; i++)
        {
            string imagePath = person_path + "image" + to_string(i) + ".jpg";
            Mat img = imread(imagePath, IMREAD_GRAYSCALE);

            if (img.empty())
            {
                cout << "Failed to read image: " << imagePath << endl;
                continue;
            }

            images.push_back(img);
            labels.push_back(label);
            successful_loads++;
        }

        if (successful_loads < 10) {
            cout << "Error: Not enough training images found. Need at least 10, found: " << successful_loads << endl;
            goto menu;
        }

        cout << "Training model with " << successful_loads << " images..." << endl;
        
        Ptr<LBPHFaceRecognizer> model = LBPHFaceRecognizer::create();
        model->train(images, labels);
        model->save("trained_model.xml");

        cout << "Training completed successfully!" << endl;
        goto menu;
        break;
    }
    case 4:
    {
        // Check if model file exists
        if (!exists("trained_model.xml")) {
            cout << "Error: No trained model found. Please train the model first!" << endl;
            goto menu;
        }

        Ptr<LBPHFaceRecognizer> model = LBPHFaceRecognizer::create();
        model->read("trained_model.xml");

        VideoCapture cap(0);
        
        // Check if camera opened successfully
        if (!cap.isOpened())
        {
            cout << "Failed to open the webcam." << endl;
            goto menu;
        }
        
        // Improved resolution
        cap.set(CAP_PROP_FRAME_WIDTH, 640);
        cap.set(CAP_PROP_FRAME_HEIGHT, 480);
        cap.set(CAP_PROP_FPS, 10);

        CascadeClassifier faceCascade;
        if (!faceCascade.load("Resources/haarcascade_frontalface_alt.xml")) {
            cout << "Error: Could not load face cascade file!" << endl;
            cap.release();
            goto menu;
        }

        cout << "Face recognition started. Press ESC to exit." << endl;
        
        string recognizedPerson;
        while (true)
        {
            Mat frame;
            cap.read(frame);
            
            if (frame.empty()) break;

            Mat frameGray;
            cvtColor(frame, frameGray, COLOR_BGR2GRAY);

            // Detect faces in the frame
            vector<Rect> faces;
            faceCascade.detectMultiScale(frameGray, faces);

            // Iterate through the detected faces and perform recognition
            for (const Rect& faceRect : faces)
            {
                // Crop the detected face region
                Mat faceROI = frameGray(faceRect);

                int predictedLabel = -1;
                double confidence = 0.0;
                model->predict(faceROI, predictedLabel, confidence);

                // Improved confidence threshold check
                if (predictedLabel != -1 && confidence < 80.0)
                {
                    recognizedPerson = "Recognized";
                }
                else
                {
                    recognizedPerson = "Unknown";
                }

                rectangle(frame, faceRect, Scalar(34, 0, 255), 3);
                
                // Display confidence value as well
                string displayText = recognizedPerson + " (" + to_string((int)confidence) + ")";
                putText(frame, displayText, Point(faceRect.x - 50, faceRect.y - 10), 
                       FONT_HERSHEY_PLAIN, 1.5, Scalar(34, 0, 255), 2);
            }

            imshow("Webcam Face Recognition", frame);

            if (waitKey(1) == 27)
            {
                break;
            }
        }

        cap.release();
        destroyAllWindows();
        goto menu;
        break;
    }
    default:
    {
        cout << "Invalid Input!" << endl;
        goto menu;
    }
    }
    return 0;
}