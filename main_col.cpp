#include <iomanip>
#include <sstream>
#include <vector>
#include <iostream>
#include <fstream>
#include <vtkCamera.h>
#include <vtkSmartPointer.h>
#include <vtkStructuredGrid.h>
#include <vtkStructuredGridGeometryFilter.h>
#include <vtkPoints.h>
#include <vtkPolyDataMapper.h>
#include <vtkActor.h>
#include <vtkRenderer.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkFrustumCoverageCuller.h>
#include <vtkTextActor.h>
#include <vtkTextProperty.h>

#include <vtkCellArray.h>
#include <vtkPolyData.h>
#include <vtkPointData.h>
#include <vtkLookupTable.h>
#include <vtkProperty.h>
#include <vtkFloatArray.h>
const int SRTM_SIZE = 1201;
std::vector<std::vector<std::vector<double>>> all_heights;
double MAX = 55;

void parser(const std::string& path, std::vector<int>& gridExistenceMap, int& gridWidth, int& gridHeight) {
    gridWidth = 0;
    gridHeight = 0;

    for (int lat = 40; lat <= 51; lat++) {
        for (int lon = 126; lon <= 142; lon++) {
            std::stringstream ss;
            ss << "N" << std::setfill('0') << std::setw(2) << lat
               << "E" << std::setfill('0') << std::setw(3) << lon << ".hgt";
            std::string filename = ss.str();
            std::ifstream file(path + filename, std::ios::in | std::ios::binary);

            std::vector<std::vector<double>> heightGrid(SRTM_SIZE, std::vector<double>(SRTM_SIZE, 0));
            bool fileExists = file.is_open();

            gridExistenceMap.push_back(fileExists ? 1 : 0);
            if (lon == 126) gridHeight++;
            if (lat == 40) gridWidth++;

            if (fileExists) {
                unsigned char buffer[2];
                for (int i = 0; i < SRTM_SIZE; ++i) {
                    for (int j = SRTM_SIZE - 1; j >= 0; --j) {
                        if (file.read(reinterpret_cast<char*>(buffer), sizeof(buffer))) {
                            double height = (buffer[0] << 8) | buffer[1];
                            if(height < 0)
                                height = 0;
                            if (height > 30000) {
                                height = 0;
                            }
                            heightGrid[SRTM_SIZE - i - 1][SRTM_SIZE - j - 1] = height  * 0.05;
                        }
                    }
                }
                all_heights.push_back(heightGrid);
                std::cout << "File loaded: " << filename << std::endl;
            } else {
                all_heights.push_back(heightGrid);
                std::cerr << "Error: File does not exist " << filename << std::endl;
            }

            file.close();
        }
    }
}

void createActors(vtkRenderer *renderer, const std::vector<int>& gridExistenceMap, int gridWidth, int gridHeight) {
    int offsetX = 0;
    int offsetY = 0;

    for (int latIdx = 0; latIdx < gridHeight; latIdx++) {
        for (int lonIdx = 0; lonIdx < gridWidth; lonIdx++) {
            size_t idx = latIdx * gridWidth + lonIdx;

            if (gridExistenceMap[idx] == 0) {
                offsetX += SRTM_SIZE;
                continue;
            }
            vtkSmartPointer<vtkLookupTable> lookupTable = vtkSmartPointer<vtkLookupTable>::New();
            lookupTable->SetRange(0.0, MAX);
            lookupTable->Build();
            lookupTable->SetNumberOfTableValues(MAX + 1);
            lookupTable->SetTableValue(0, 0.0, 0.0, 1.0, 1.0);

            for (int i = 1; i <= MAX; ++i) {
                double red = 0.6 * (double)i / MAX;
                double green = 1.0 - 0.7 * (double)i / MAX;
                double blue = 0.0;
                lookupTable->SetTableValue(i, red, green, blue, 1.0);
            }

            vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
            vtkSmartPointer<vtkFloatArray> heights = vtkSmartPointer<vtkFloatArray>::New();
            heights->SetName("Heights");


            for (int i = 0; i < SRTM_SIZE; ++i) {
                for (int j = 0; j < SRTM_SIZE; ++j) {
                    double x = j + offsetX;
                    double y = i + offsetY;
                    double z = all_heights[idx][i][j];
                    points->InsertNextPoint(x, y, z);
                    heights->InsertNextValue(z);
                }
            }

            vtkSmartPointer<vtkStructuredGrid> structuredGrid = vtkSmartPointer<vtkStructuredGrid>::New();
            structuredGrid->SetDimensions(SRTM_SIZE, SRTM_SIZE, 1);
            structuredGrid->SetPoints(points);
            structuredGrid->GetPointData()->SetScalars(heights);
            vtkSmartPointer<vtkStructuredGridGeometryFilter> geomFilter = vtkSmartPointer<vtkStructuredGridGeometryFilter>::New();
            geomFilter->SetInputData(structuredGrid);

            vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
            mapper->SetInputConnection(geomFilter->GetOutputPort());
            mapper->SetLookupTable(lookupTable);
            mapper->ScalarVisibilityOn();
            mapper->SetScalarRange(0, MAX);
            vtkSmartPointer<vtkActor> actor = vtkSmartPointer<vtkActor>::New();
            actor->SetMapper(mapper);
            renderer->AddActor(actor);


            offsetX += SRTM_SIZE;
        }

        offsetY += SRTM_SIZE;
        offsetX = 0;
    }
}

int main(int argc, char *argv[]) {
    std::string folderPath = "../Maps/";
    std::vector<int> gridExistenceMap;
    int gridWidth, gridHeight;

    parser(folderPath, gridExistenceMap, gridWidth, gridHeight);

    vtkSmartPointer<vtkRenderer> renderer = vtkSmartPointer<vtkRenderer>::New();
    vtkSmartPointer<vtkFrustumCoverageCuller> culler = vtkSmartPointer<vtkFrustumCoverageCuller>::New();
    culler->SetMinimumCoverage(0.0);
    renderer->AddCuller(culler);
    createActors(renderer, gridExistenceMap, gridWidth, gridHeight);
    renderer->ResetCamera();

    vtkCamera *camera = renderer->GetActiveCamera();
    if(camera) {
    camera->Zoom(5.0);
    camera->Elevation(-10);
    }

    vtkSmartPointer<vtkRenderWindow> renderWindow = vtkSmartPointer<vtkRenderWindow>::New();
    renderWindow->AddRenderer(renderer);
    vtkSmartPointer<vtkRenderWindowInteractor> renderWindowInteractor = vtkSmartPointer<vtkRenderWindowInteractor>::New();
    renderWindowInteractor->SetRenderWindow(renderWindow);

    vtkSmartPointer<vtkInteractorStyleTrackballCamera> style = vtkSmartPointer<vtkInteractorStyleTrackballCamera>::New();
    renderWindowInteractor->SetInteractorStyle(style);

    renderWindow->Render();
    renderWindowInteractor->Start();

    return 0;
}

