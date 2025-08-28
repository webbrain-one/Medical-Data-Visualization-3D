#pragma once

// ITK includes
#include "itkConfidenceConnectedImageFilter.h"
#include "itkCastImageFilter.h"
#include "itkCurvatureFlowImageFilter.h"
#include "itkImageFileReader.h"
#include "itkImageFileWriter.h"
#include "itkVTKImageExport.h"
#include "itkVTKImageImport.h"

// VTK includes
#include <vtkSmartPointer.h>
#include <vtkImageData.h>
#include <vtkDICOMImageReader.h>
#include <vtkRenderer.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkSmartVolumeMapper.h>
#include <vtkVolumeProperty.h>
#include <vtkPiecewiseFunction.h>
#include <vtkColorTransferFunction.h>
#include <vtkMetaImageReader.h>
#include <vtkFixedPointVolumeRayCastMapper.h>
#include <vtkVolumeRayCastMapper.h>
#include <vtkGPUVolumeRayCastMapper.h>
#include <vtkImageImport.h>
#include <vtkImageExport.h>
#include <vtkImageActor.h>
#include <vtkVolume.h>

// Standard includes
#include <iostream>
#include <string>
#include <stdexcept>
#include <filesystem>
#include <vector>
#include <array>

namespace MedicalSegmentation {

/**
 * @brief ITK image type definitions for 3D medical imaging
 */
using InternalPixelType = float;
using OutputPixelType = unsigned char;
static constexpr unsigned int Dimension = 3;

using InternalImageType = itk::Image<InternalPixelType, Dimension>;
using OutputImageType = itk::Image<OutputPixelType, Dimension>;

/**
 * @brief Default seed points for brain white matter segmentation
 * These coordinates are optimized for typical brain MRI datasets
 */
static const std::vector<std::array<unsigned int, 3>> DEFAULT_SEED_POINTS = {
    {{118, 133, 92}},
    {{63, 135, 94}},
    {{63, 157, 90}},
    {{111, 150, 90}},
    {{111, 50, 88}}
};

/**
 * @brief Connects ITK and VTK pipelines for seamless data transfer
 * @tparam ITK_Exporter ITK exporter type
 * @tparam VTK_Importer VTK importer type
 * @param exporter ITK exporter instance
 * @param importer VTK importer instance
 */
template <typename ITK_Exporter, typename VTK_Importer> 
void connectITKToVTKPipeline(ITK_Exporter exporter, VTK_Importer* importer) {
    importer->SetUpdateInformationCallback(exporter->GetUpdateInformationCallback());
    importer->SetPipelineModifiedCallback(exporter->GetPipelineModifiedCallback());
    importer->SetWholeExtentCallback(exporter->GetWholeExtentCallback());
    importer->SetSpacingCallback(exporter->GetSpacingCallback());
    importer->SetOriginCallback(exporter->GetOriginCallback());
    importer->SetScalarTypeCallback(exporter->GetScalarTypeCallback());
    importer->SetNumberOfComponentsCallback(exporter->GetNumberOfComponentsCallback());
    importer->SetPropagateUpdateExtentCallback(exporter->GetPropagateUpdateExtentCallback());
    importer->SetUpdateDataCallback(exporter->GetUpdateDataCallback());
    importer->SetDataExtentCallback(exporter->GetDataExtentCallback());
    importer->SetBufferPointerCallback(exporter->GetBufferPointerCallback());
    importer->SetCallbackUserData(exporter->GetCallbackUserData());
}

/**
 * @brief Connects VTK and ITK pipelines for reverse data transfer
 * @tparam VTK_Exporter VTK exporter type
 * @tparam ITK_Importer ITK importer type
 * @param exporter VTK exporter instance
 * @param importer ITK importer instance
 */
template <typename VTK_Exporter, typename ITK_Importer> 
void connectVTKToITKPipeline(VTK_Exporter* exporter, ITK_Importer importer) {
    importer->SetUpdateInformationCallback(exporter->GetUpdateInformationCallback());
    importer->SetPipelineModifiedCallback(exporter->GetPipelineModifiedCallback());
    importer->SetWholeExtentCallback(exporter->GetWholeExtentCallback());
    importer->SetSpacingCallback(exporter->GetSpacingCallback());
    importer->SetOriginCallback(exporter->GetOriginCallback());
    importer->SetScalarTypeCallback(exporter->GetScalarTypeCallback());
    importer->SetNumberOfComponentsCallback(exporter->GetNumberOfComponentsCallback());
    importer->SetPropagateUpdateExtentCallback(exporter->GetPropagateUpdateExtentCallback());
    importer->SetUpdateDataCallback(exporter->GetUpdateDataCallback());
    importer->SetDataExtentCallback(exporter->GetDataExtentCallback());
    importer->SetBufferPointerCallback(exporter->GetBufferPointerCallback());
    importer->SetCallbackUserData(exporter->GetCallbackUserData());
}


/**
 * @brief Extracts filename from full path using modern C++ filesystem
 * @param inputFile Full file path
 * @return Filename without path
 */
std::string extractFileName(const std::string& inputFile) {
    try {
        std::filesystem::path filePath(inputFile);
        return filePath.filename().string();
    } catch (const std::exception& e) {
        throw std::invalid_argument("Invalid file path: " + inputFile);
    }
}

/**
 * @brief Extracts directory path from full file path
 * @param inputFile Full file path
 * @return Directory path
 */
std::string extractDirectoryPath(const std::string& inputFile) {
    try {
        std::filesystem::path filePath(inputFile);
        return filePath.parent_path().string();
    } catch (const std::exception& e) {
        throw std::invalid_argument("Invalid file path: " + inputFile);
    }
}

/**
 * @brief Validates if file exists and is readable
 * @param filePath Path to file
 * @throws std::runtime_error if file doesn't exist or isn't readable
 */
void validateInputFile(const std::string& filePath) {
    if (filePath.empty()) {
        throw std::invalid_argument("File path cannot be empty");
    }
    
    if (!std::filesystem::exists(filePath)) {
        throw std::runtime_error("File does not exist: " + filePath);
    }
    
    if (!std::filesystem::is_regular_file(filePath)) {
        throw std::runtime_error("Path is not a regular file: " + filePath);
    }
}


/**
 * @brief Performs confidence connected segmentation with modern C++ practices
 * @param inputFilePath Optional input file path (if empty, prompts user)
 * @param customSeedPoints Optional custom seed points (if empty, uses defaults)
 * @throws std::runtime_error if segmentation fails
 * @throws std::invalid_argument if input parameters are invalid
 */
void performConfidenceConnectedSegmentation(const std::string& inputFilePath = "",
                                           const std::vector<std::array<unsigned int, 3>>& customSeedPoints = {}) {
    try {
        // Get input file path
        std::string filePath = inputFilePath;
        if (filePath.empty()) {
            std::cout << "Enter input image file path: ";
            std::getline(std::cin, filePath);
        }
        
        // Validate input
        validateInputFile(filePath);
        
        // Use custom seed points or defaults
        const auto& seedPoints = customSeedPoints.empty() ? DEFAULT_SEED_POINTS : customSeedPoints;
        
        std::cout << "Processing file: " << filePath << std::endl;
        std::cout << "Using " << seedPoints.size() << " seed points for segmentation..." << std::endl;
        
        // Set up ITK pipeline with smart pointers
        using CastingFilterType = itk::CastImageFilter<InternalImageType, OutputImageType>;
        using ReaderType = itk::ImageFileReader<InternalImageType>;
        using CurvatureFlowFilterType = itk::CurvatureFlowImageFilter<InternalImageType, InternalImageType>;
        using ConfidenceConnectedFilterType = itk::ConfidenceConnectedImageFilter<InternalImageType, InternalImageType>;
        
        auto reader = ReaderType::New();
        auto caster = CastingFilterType::New();
        auto smoothingFilter = CurvatureFlowFilterType::New();
        auto confidenceFilter = ConfidenceConnectedFilterType::New();
        
        // Configure reader
        reader->SetFileName(filePath);

        // Configure ITK pipeline
        smoothingFilter->SetInput(reader->GetOutput());
        confidenceFilter->SetInput(smoothingFilter->GetOutput());
        caster->SetInput(confidenceFilter->GetOutput());
        
        // Set smoothing parameters (optimized for brain tissue)
        smoothingFilter->SetNumberOfIterations(7);
        smoothingFilter->SetTimeStep(0.05);
        
        // Configure confidence connected filter parameters
        confidenceFilter->SetMultiplier(2.5);
        confidenceFilter->SetNumberOfIterations(5);
        confidenceFilter->SetInitialNeighborhoodRadius(2);
        confidenceFilter->SetReplaceValue(255);
        
        // Add seed points for segmentation
        for (const auto& seedPoint : seedPoints) {
            InternalImageType::IndexType index;
            index[0] = seedPoint[0];
            index[1] = seedPoint[1];
            index[2] = seedPoint[2];
            confidenceFilter->AddSeed(index);
            std::cout << "Added seed point: (" << seedPoint[0] << ", " 
                      << seedPoint[1] << ", " << seedPoint[2] << ")" << std::endl;
        }
        
        // Update pipeline to perform segmentation
        std::cout << "Performing segmentation..." << std::endl;
        caster->Update();

        // Set up ITK to VTK pipeline conversion
        std::cout << "Converting to VTK format for visualization..." << std::endl;
        
        using ExportFilterType = itk::VTKImageExport<OutputImageType>;
        auto itkExporter = ExportFilterType::New();
        itkExporter->SetInput(caster->GetOutput());
        
        auto vtkImporter = vtkSmartPointer<vtkImageImport>::New();
        connectITKToVTKPipeline(itkExporter, vtkImporter);
        
        // Update the VTK pipeline
        vtkImporter->Update();
        
        // Get the image data for volume rendering
        auto imageData = vtkSmartPointer<vtkImageData>::New();
        imageData->ShallowCopy(vtkImporter->GetOutput());
        
        if (!imageData || imageData->GetNumberOfPoints() == 0) {
            throw std::runtime_error("Failed to convert segmented image to VTK format");
        }
        
        std::cout << "Segmentation complete. Setting up 3D visualization..." << std::endl;

        // Create volume mapper with GPU acceleration
        auto volumeMapper = vtkSmartPointer<vtkGPUVolumeRayCastMapper>::New();
        volumeMapper->SetBlendModeToComposite();
        volumeMapper->SetInputData(imageData);
        
        // Create optimized transfer functions for segmented brain tissue
        auto gradientOpacity = vtkSmartPointer<vtkPiecewiseFunction>::New();
        gradientOpacity->AddPoint(1, 0.0);
        gradientOpacity->AddPoint(5, 0.1);
        gradientOpacity->AddPoint(100, 1.0);
        
        auto scalarOpacity = vtkSmartPointer<vtkPiecewiseFunction>::New();
        scalarOpacity->AddPoint(0, 0.0);      // Background (transparent)
        scalarOpacity->AddPoint(127, 0.1);    // Transition
        scalarOpacity->AddPoint(255, 0.8);    // Segmented tissue (visible)
        
        // Create color transfer function optimized for segmentation results
        auto colorFunction = vtkSmartPointer<vtkColorTransferFunction>::New();
        colorFunction->AddRGBPoint(0, 0.0, 0.0, 0.0);        // Black background
        colorFunction->AddRGBPoint(127, 0.5, 0.5, 0.9);      // Blue transition
        colorFunction->AddRGBPoint(255, 1.0, 0.8, 0.8);      // Light red for segmented tissue

        // Simplified and optimized color mapping for segmentation visualization

        // Configure volume properties for segmentation visualization
        auto volumeProperty = vtkSmartPointer<vtkVolumeProperty>::New();
        volumeProperty->ShadeOff();
        volumeProperty->SetInterpolationTypeToLinear();
        volumeProperty->SetAmbient(0.3);      // Increased for better visibility
        volumeProperty->SetDiffuse(0.7);
        volumeProperty->SetSpecular(0.3);
        volumeProperty->SetSpecularPower(15.0);
        
        // Apply transfer functions
        volumeProperty->SetColor(colorFunction);
        volumeProperty->SetScalarOpacity(scalarOpacity);
        volumeProperty->SetGradientOpacity(gradientOpacity);
        
        // Create volume actor
        auto volume = vtkSmartPointer<vtkVolume>::New();
        volume->SetMapper(volumeMapper);
        volume->SetProperty(volumeProperty);
        
        // Set up rendering environment
        auto renderer = vtkSmartPointer<vtkRenderer>::New();
        renderer->SetBackground(0.2, 0.2, 0.3);  // Darker background for better contrast
        renderer->AddVolume(volume);
        renderer->ResetCamera();
        
        auto renderWindow = vtkSmartPointer<vtkRenderWindow>::New();
        renderWindow->AddRenderer(renderer);
        renderWindow->SetSize(900, 700);  // Larger window for better visualization
        renderWindow->SetWindowName("Brain White Matter Segmentation - 3D Visualization");
        
        // Configure interaction
        auto interactorStyle = vtkSmartPointer<vtkInteractorStyleTrackballCamera>::New();
        auto renderWindowInteractor = vtkSmartPointer<vtkRenderWindowInteractor>::New();
        renderWindowInteractor->SetInteractorStyle(interactorStyle);
        renderWindowInteractor->SetRenderWindow(renderWindow);
        
        // Start visualization
        std::cout << "Starting 3D visualization. Use mouse to interact with the volume." << std::endl;
        std::cout << "Left mouse: Rotate, Right mouse: Zoom, Middle mouse: Pan" << std::endl;
        
        renderWindow->Render();
        renderWindowInteractor->Start();
        
    } catch (const std::exception& e) {
        std::cerr << "Error in confidence connected segmentation: " << e.what() << std::endl;
        throw;
    } catch (...) {
        std::cerr << "Unknown error occurred during segmentation" << std::endl;
        throw;
    }
}

} // namespace MedicalSegmentation

/**
 * @brief Legacy wrapper function for backward compatibility
 * Calls the modern implementation with default parameters
 */
void confidenceSeg() {
    MedicalSegmentation::performConfidenceConnectedSegmentation();
}
