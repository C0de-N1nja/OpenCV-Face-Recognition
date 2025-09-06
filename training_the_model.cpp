#include <opencv2/opencv.hpp>
#include <opencv2/face.hpp>
#include <iostream>
#include <filesystem>

using namespace cv;
using namespace cv::face;
using namespace std;

int main()
{
    CascadeClassifier faceCascade;
    faceCascade.load("Resources/haarcascade_frontalface_alt.xml");

    string personFolderPath = "DataSet/Person1";

    vector<Mat> faceSamples;
    vector<int> labels;

    int personLabel = 0;

    for (const auto& imageFile : filesystem::directory_iterator(personFolderPath))
    {
        Mat img = imread(imageFile.path().string());
        if (!img.empty())
        {
            Mat imgGray;
            cvtColor(img, imgGray, COLOR_BGR2GRAY);

            vector<Rect> faces;
            faceCascade.detectMultiScale(imgGray, faces);

            for (const Rect& faceRect : faces)
            {
                Mat faceROI = imgGray(faceRect);
                faceSamples.push_back(faceROI);
                labels.push_back(personLabel);
            }
        }
    }

    Ptr<LBPHFaceRecognizer> recognizer = LBPHFaceRecognizer::create();

    recognizer->train(faceSamples, labels);
    recognizer->save("trained_model.xml");

    VideoCapture cap(0);
    cap.set(CAP_PROP_FRAME_WIDTH, 100);
    cap.set(CAP_PROP_FRAME_HEIGHT, 300);
    cap.set(CAP_PROP_FPS, 10);

    if (!cap.isOpened())
    {
        cout << "Failed to open the webcam." << endl;
        return -1;
    }

    while (true)
    {
        Mat frame;
        cap.read(frame);

        Mat frameGray;
        cvtColor(frame, frameGray, COLOR_BGR2GRAY);

        vector<Rect> faces;
        faceCascade.detectMultiScale(frameGray, faces);

        for (const Rect& faceRect : faces)
        {
            Mat faceROI = frameGray(faceRect);

            int predictedLabel = recognizer->predict(faceROI);

            string recognizedPerson = "Unknown"; // Default for unrecognized faces

            if (predictedLabel == 0)
            {
                recognizedPerson = "Person1"; // Replace with the appropriate person's name for label 0
            }
            else if (predictedLabel == 1)
            {
                recognizedPerson = "Person2"; // Replace with the appropriate person's name for label 1
            }
            rectangle(frame, faceRect, Scalar(34, 0, 255), 3);
            putText(frame, recognizedPerson, Point(faceRect.x, faceRect.y - 10), FONT_HERSHEY_PLAIN, 1.5, Scalar(34, 0, 255), 2);
        }

        imshow("Webcam Face Recognition", frame);

        if (waitKey(1) == 27)
        {
            break;
        }
    }

    cap.release();

    return 0;
}
