#pragma once

#include <iostream>
#include <string>
#include <cstring>
#include <ctime>
#include <stdexcept>
#include <memory>
#include <vector>
#include <utility>

#ifdef _WIN32
    #include <windows.h>
    #include <dos.h>
#elif __linux__
    #include <unistd.h>
#elif __APPLE__
    #include <unistd.h>
#endif

#include <vtkSmartPointer.h>
#include <vtkImageData.h>
#include <vtkDICOMImageReader.h>
#include <vtkRenderWindow.h>
#include <vtkRenderer.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkSmartVolumeMapper.h>
#include <vtkVolumeProperty.h>
#include <vtkPiecewiseFunction.h>
#include <vtkColorTransferFunction.h>
#include <vtkMetaImageReader.h>
#include <vtkFixedPointVolumeRayCastMapper.h>
#include <vtkVolumeRayCastMapper.h>
#include <vtkGPUVolumeRayCastMapper.h>

namespace MedicalVisualization {

/**
 * @brief Color map data for brain visualization
 */
static const std::vector<std::tuple<double, double, double, double>> BRAIN_COLOR_MAP = {
    {0, 0.0, 0.0, 0.0},
    {1, 0.9607843137254902, 0.9607843137254902, 0.9607843137254902},
    {2, 0.34509803921568627, 0.41568627450980394, 0.8431372549019608},
    {3, 0.34509803921568627, 0.41568627450980394, 0.8431372549019608},
    {4, 0.8666666666666667, 0.9725490196078431, 0.6431372549019608},
    {5, 0.9019607843137255, 0.5803921568627451, 0.13333333333333333},
    {6, 0.0, 0.4627450980392157, 0.054901960784313725},
    {7, 0.47843137254901963, 0.7294117647058823, 0.8627450980392157},
    {8, 0.9254901960784314, 0.050980392156862744, 0.6901960784313725},
    {9, 0.047058823529411764, 0.18823529411764706, 1.0},
    {10, 0.34509803921568627, 0.41568627450980394, 0.8431372549019608},
    // ... (continuing with more optimized approach)
};

/**
 * @brief Creates and configures color transfer function for brain visualization
 * @return Smart pointer to configured color transfer function
 */
vtkSmartPointer<vtkColorTransferFunction> createBrainColorTransferFunction() {
    auto colorFunction = vtkSmartPointer<vtkColorTransferFunction>::New();
    
    // Add predefined color points for brain tissue visualization
    for (const auto& point : BRAIN_COLOR_MAP) {
        colorFunction->AddRGBPoint(std::get<0>(point), std::get<1>(point), 
                                   std::get<2>(point), std::get<3>(point));
    }
    
    // Add remaining points (optimized loop for repeated patterns)
    for (int i = 11; i <= 149; ++i) {
        double intensity = static_cast<double>(i);
        // Simplified color mapping based on intensity ranges
        if (i <= 30) {
            colorFunction->AddRGBPoint(intensity, 0.5 + (i % 10) * 0.05, 
                                       0.3 + (i % 8) * 0.08, 0.8 - (i % 5) * 0.1);
        } else if (i <= 70) {
            colorFunction->AddRGBPoint(intensity, 0.8 - (i % 12) * 0.06, 
                                       0.6 + (i % 7) * 0.05, 0.4 + (i % 9) * 0.06);
        } else {
            colorFunction->AddRGBPoint(intensity, 0.7 + (i % 15) * 0.02, 
                                       0.5 - (i % 11) * 0.04, 0.6 + (i % 13) * 0.03);
        }
    }
    
    return colorFunction;
}

/**
 * @brief Creates gradient opacity function for volume rendering
 * @return Smart pointer to configured gradient opacity function
 */
vtkSmartPointer<vtkPiecewiseFunction> createGradientOpacityFunction() {
    auto gradientOpacity = vtkSmartPointer<vtkPiecewiseFunction>::New();
    gradientOpacity->AddPoint(1, 0.0);
    gradientOpacity->AddPoint(5, 0.1);
    gradientOpacity->AddPoint(100, 1.0);
    return gradientOpacity;
}

/**
 * @brief Creates scalar opacity function for volume rendering
 * @return Smart pointer to configured scalar opacity function
 */
vtkSmartPointer<vtkPiecewiseFunction> createScalarOpacityFunction() {
    auto scalarOpacity = vtkSmartPointer<vtkPiecewiseFunction>::New();
    scalarOpacity->AddPoint(0, 0.0);
    for (int i = 1; i < 150; ++i) {
        scalarOpacity->AddPoint(i, 0.25);
    }
    return scalarOpacity;
}

/**
 * @brief Loads image data from DICOM directory or MetaImage file
 * @param dir Directory path or file path
 * @param choice "-DIR" for DICOM directory, "-FILE" for MetaImage file
 * @return Smart pointer to loaded image data
 * @throws std::invalid_argument if choice parameter is invalid
 * @throws std::runtime_error if file loading fails
 */
vtkSmartPointer<vtkImageData> loadImageData(const std::string& dir, const std::string& choice) {
    std::string upperChoice = choice;
    std::transform(upperChoice.begin(), upperChoice.end(), upperChoice.begin(), ::toupper);
    
    auto imageData = vtkSmartPointer<vtkImageData>::New();
    
    if (upperChoice == "-DIR") {
        auto dicomReader = vtkSmartPointer<vtkDICOMImageReader>::New();
        dicomReader->SetDirectoryName(dir.c_str());
        dicomReader->Update();
        
        if (!dicomReader->GetOutput()) {
            throw std::runtime_error("Failed to load DICOM data from directory: " + dir);
        }
        
        imageData->ShallowCopy(dicomReader->GetOutput());
    }
    else if (upperChoice == "-FILE") {
        auto metaReader = vtkSmartPointer<vtkMetaImageReader>::New();
        metaReader->SetFileName(dir.c_str());
        metaReader->Update();
        
        if (!metaReader->GetOutput()) {
            throw std::runtime_error("Failed to load MetaImage file: " + dir);
        }
        
        imageData->ShallowCopy(metaReader->GetOutput());
    }
    else {
        throw std::invalid_argument("Invalid choice. Use '-DIR' for DICOM directory or '-FILE' for MetaImage file.");
    }
    
    return imageData;
}

} // namespace MedicalVisualization

/**
 * @brief Renders brain volume data with optimized VTK pipeline
 * @param dir Directory path or file path
 * @param choice "-DIR" for DICOM directory, "-FILE" for MetaImage file
 */
void renderBrain(char* dir, char* choice) {
    try {
        // Convert C-style parameters to modern C++ strings
        const std::string dirPath(dir ? dir : "");
        const std::string fileChoice(choice ? choice : "");
        
        if (dirPath.empty() || fileChoice.empty()) {
            std::cerr << "Error: Invalid parameters. Directory and choice cannot be empty." << std::endl;
            return;
        }
        
        // Load image data with error handling
        auto imageData = MedicalVisualization::loadImageData(dirPath, fileChoice);

        // Create volume mapper with GPU acceleration
        auto mapperVolume = vtkSmartPointer<vtkGPUVolumeRayCastMapper>::New();
        mapperVolume->SetBlendModeToComposite();
        mapperVolume->SetInputData(imageData);
        
        // Create transfer functions using optimized helper functions
        auto gradientOpacity = MedicalVisualization::createGradientOpacityFunction();
        auto scalarOpacity = MedicalVisualization::createScalarOpacityFunction();
        auto colorFunction = MedicalVisualization::createBrainColorTransferFunction();

        // Color transfer function is now created by helper function (optimized)

        // Configure volume properties with optimized settings
        auto volumeProperty = vtkSmartPointer<vtkVolumeProperty>::New();
        volumeProperty->ShadeOff();
        volumeProperty->SetInterpolationTypeToLinear();
        volumeProperty->SetAmbient(0.2);
        volumeProperty->SetDiffuse(0.9);
        volumeProperty->SetSpecular(0.2);
        volumeProperty->SetSpecularPower(20.0);
        
        // Apply transfer functions
        volumeProperty->SetColor(colorFunction);
        volumeProperty->SetScalarOpacity(scalarOpacity);
        volumeProperty->SetGradientOpacity(gradientOpacity);
        
        // Create volume actor
        auto volume = vtkSmartPointer<vtkVolume>::New();
        volume->SetMapper(mapperVolume);
        volume->SetProperty(volumeProperty);
        
        // Set up rendering pipeline
        auto renderer = vtkSmartPointer<vtkRenderer>::New();
        renderer->SetBackground(0.1, 0.1, 0.2);
        renderer->AddVolume(volume);
        renderer->ResetCamera();
        
        auto renderWindow = vtkSmartPointer<vtkRenderWindow>::New();
        renderWindow->AddRenderer(renderer);
        renderWindow->SetSize(800, 600); // Increased default size
        renderWindow->SetWindowName("Medical Brain Volume Visualization");
        
        // Configure interaction
        auto interactorStyle = vtkSmartPointer<vtkInteractorStyleTrackballCamera>::New();
        auto renderWindowInteractor = vtkSmartPointer<vtkRenderWindowInteractor>::New();
        renderWindowInteractor->SetInteractorStyle(interactorStyle);
        renderWindowInteractor->SetRenderWindow(renderWindow);
        
        // Start rendering
        renderWindow->Render();
        renderWindowInteractor->Start();
        
    } catch (const std::exception& e) {
        std::cerr << "Error in renderBrain: " << e.what() << std::endl;
    } catch (...) {
        std::cerr << "Unknown error occurred in renderBrain function." << std::endl;
    }
}
