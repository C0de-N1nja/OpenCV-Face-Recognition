#include <opencv2/opencv.hpp>
#include <opencv2/face.hpp>
#include <filesystem>

using namespace std;
using namespace cv;
using namespace cv::face;
using namespace filesystem;

int main()
{
    //string Data_Set_Path;
    string Data_Set_Path = "DataSet";
    if(! exists(Data_Set_Path))
    {
        Data_Set_Path = "DataSet";
        create_directory(Data_Set_Path);
    }

    vector<Mat> images;
    vector<int> labels;
    int label = 0;

    for (const auto& personDir : directory_iterator(Data_Set_Path))
    {
        if (!is_directory(personDir))
            continue;

        for (const auto& imageFile : directory_iterator(personDir))
        {
            string imagePath = imageFile.path().string();
            Mat img = imread(imagePath, IMREAD_GRAYSCALE);

            if (img.empty())
            {
                cout << "Failed to read image: " << imagePath << endl;
                continue;
            }

            images.push_back(img);
            labels.push_back(label);
        }

        label++;
    }

    Ptr<LBPHFaceRecognizer> model = LBPHFaceRecognizer::create();
    model->train(images, labels);
    model->save("trained_model.xml");

    system("cls");
    cout << "Training completed successfully!" << endl;

    return 0;
}