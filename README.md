# Semantic Object Relations for Robotic Applications

Robots need to understand how objects in its environment physically interact with each other.
This library provides methods to extract a support relation between objects.
A support relation is represented as a graph, in which nodes are objects and edges indicate support.
We consider object A to support object B, iff removing A causes B to lose its motionless state.

## Example

The following examples illustrates how to extract support relations from a segmented point cloud.

Input Point Cloud (Color)     |  Input Point Cloud (Labels)  | Extracted Support Graph
:----------------------------:|:----------------------------:|:----------------------------:
![Input Point Cloud (Color)](SemanticObjectRelations/data/readme/example-point-cloud-color.png)  |  ![Input Point Cloud (Labels)](SemanticObjectRelations/data/readme/example-point-cloud-labels.png) | ![Extracted Support Graph](SemanticObjectRelations/data/readme/example-support-graph.png)


[example.cpp](example.cpp)

```cpp
int main(int argc, const char* argv[])
{
    // set log implementation
    semrel::LogInterface::setImplementation(std::make_shared<FilterStdLog>());
    
    // pcd file with example point cloud
    std::string pcdFilename = "segmented-point-cloud.pcd";
    if (argc > 1)
    {
        pcdFilename = argv[1];
    }
    // output filename
    std::string graphOutputFilename = "support-graph";
    if (argc > 2)
    {
        graphOutputFilename = argv[2];
    }
    
    pcl::PointCloud<pcl::PointXYZRGBL>::Ptr pointcloud(new pcl::PointCloud<pcl::PointXYZRGBL>());
    
    // load point cloud
    SR_LOG_INFO << "Loading point cloud from '" << pcdFilename << "' ...";
    if (pcl::io::loadPCDFile<pcl::PointXYZRGBL>(pcdFilename, *pointcloud))
    {
        SR_LOG_ERROR << "Could not load PCD file '" << pcdFilename << "'.";
        return -1;
    }
    SR_LOG_VERBOSE << "Done (" << pointcloud->size() << " points).";
    
    
    // extract objects
    semrel::ShapeExtraction shapeExtraction;
    shapeExtraction.setMaxIterations(100);
    shapeExtraction.setDistanceThreshold(5.0);
    shapeExtraction.setMinInlierRate(0.7);
    shapeExtraction.setOutlierRate(0.00125);
    shapeExtraction.setConcurrencyEnabled(true);
    
    SR_LOG_IMPORTANT << "Running shape extraction ...";
    semrel::ShapeExtractionResult shapexResult = shapeExtraction.extract(*pointcloud);
    SR_LOG_INFO << "Done.";
    
    semrel::ShapeSet shapes = shapexResult.getShapeSet();
    SR_LOG_IMPORTANT << "Extracted shapes: " << shapes;
    

    // analyze support relations
    semrel::SupportAnalysis supportAnalysis;
    supportAnalysis.setGravityVector(- Eigen::Vector3f::UnitZ());
    supportAnalysis.setContactMargin(10);
    supportAnalysis.setVertSepPlaneAngleMax(10);
    supportAnalysis.setSupportAreaRatioMin(0.7);
    
    SR_LOG_IMPORTANT << "Performing support analysis ...";
    semrel::SupportGraph supportGraph = supportAnalysis.performSupportAnalysis(shapes);
    SR_LOG_INFO << "Done.";
    
    SR_LOG_IMPORTANT << supportGraph.str();
    // writes a png file of the support graph
    semrel::SupportGraph::getGraphvizWriter().write(supportGraph, graphOutputFilename);

    return 0;
}
```

## Citation

If you use this code, please consider citing the following paper:

    @ARTICLE {KartmannPaus2018,
      author = {Rainer Kartmann, Fabian Paus, Markus Grotz and Tamim Asfour},
      title = {Extraction of Physically Plausible Support Relations to Predict and Validate Manipulation Action Effects},
      journal = {IEEE Robotics and Automation Letters (RA-L)},
      year = {2018},
   }

If you encounter any problems with the code, please contact us via the issue tracker or mail:
* Fabian Paus: paus@kit.edu
* Rainer Kartmann: rainer.kartmann@student.kit.edu
