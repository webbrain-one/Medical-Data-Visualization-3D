#include <iostream>
#include <string>
#include <cstring>
#include <ctime>
#include <cstdlib>

#ifdef _WIN32
    #include <windows.h>
    #include <dos.h>
#elif __linux__
    #include <unistd.h>
#elif __APPLE__
    #include <unistd.h>
#endif

#include "vtkVolumeRenderer.h"

#include "FixedPointVolumeRayCastMapperCT.h"

#include "ConfidenceConnected3D.h"

#include "readDICOMSeries.h"

#include "itkWaterShedCode.h"


std::string s;

void delay(const std::string& str)
{
    for(size_t i = 0; i < str.size(); i++)
    {
        std::cout << str[i];
    }
    std::cout << std::endl;
}


int main()
{
    while(true)
    {
        std::cout << "\nSelect operation code:" << std::endl;
        std::cout << "Code 1: Volume Rendering for Brain Data" << std::endl;
        std::cout << "Code 2: Volume Rendering for CT Bone Data" << std::endl;
        std::cout << "Code 3: Medical Data Watershed Segmentation" << std::endl;
        std::cout << "Code 4: DICOM file Series Viewer" << std::endl;
        std::cout << "Code 5: Confidence Connected Segmentation of Brain White Matter" << std::endl;
        std::cout << "Type E/e to Exit" << std::endl;
        char c;
        std::cout << ">> ";
        std::cin >> c;
        if (c == 'E' || c == 'e')
            return EXIT_SUCCESS;

        std::string dir, type;
        std::cin.ignore(); // Clear input buffer
        switch(c)
        {
        case '1':
            s = "Volume Rendering for Brain Data";
            delay(s);
            std::cout << "Enter directory/filepath file_type[ '-FILE / -DIR' ]: ";
            std::cin >> dir >> type;
            renderBrain(const_cast<char*>(dir.c_str()), const_cast<char*>(type.c_str()));
            break;
        case '2':
            s = "Volume Rendering for CT Bone Data";
            delay(s);
            renderBone();
            break;
        case '3':
            s = "Medical Data Watershed Segmentation";
            delay(s);
            std::cout << "Enter file path: ";
            std::string file_name;
            std::cin >> file_name;
            watershedSegmentation(const_cast<char*>(file_name.c_str()));
            break;
        case '4':
            s = "DICOM file Series Viewer";
            delay(s);
            std::cout << "Enter directory path: ";
            std::cin >> dir;
            showSeries(const_cast<char*>(dir.c_str()));
            break;
        case '5':
            s = "Confidence Connected Segmentation of Brain White Matter";
            delay(s);
            confidenceSeg();
            break;
        }
    }
    return EXIT_SUCCESS;
}
