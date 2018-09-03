
set(TARGET_NAME ${PROJECT_NAME})

find_package(Eigen3 REQUIRED)
include_directories(System ${Eigen3_INCLUDE_DIR})

find_package(Boost REQUIRED)
if (Boost_FOUND)
    include_directories(${Boost_INCLUDE_DIR})
endif()

find_package(PCL 1.8 QUIET REQUIRED COMPONENTS common features io sample_consensus)
if(PCL_FOUND)
    include_directories(${PCL_INCLUDE_DIRS})
endif()

find_package(Bullet REQUIRED)
if(BULLET_FOUND)
    include_directories(SYSTEM ${BULLET_INCLUDE_DIR})
    BulletCheckPrecision()
endif()

set(LIBRARIES
    ${BULLET_LIBRARIES}
    ${PCL_LIBRARIES}
)

find_package(EigenLgsm)
if(EigenLgsm_FOUND)
    include_directories(SYSTEM ${EigenLgsm_INCLUDE_DIR})
endif()

find_package(OpenCV)
if(OpenCV_FOUND)
    include_directories(SYSTEM ${OpenCV_INCLUDE_DIRS})
endif()

find_package(BFL)
if (BFL_FOUND)
    include_directories(SYSTEM "${BFL_INCLUDE_DIR}")
    message(STATUS "BFL_INCLUDE_DIR: ${BFL_INCLUDE_DIR}")
endif()

set(SEMREL_ENABLE_KINEMATIC_RELATIONS OFF)
if (EigenLgsm_FOUND AND OpenCV_FOUND AND BFL_FOUND)
    set(SEMREL_ENABLE_KINEMATIC_RELATIONS ON)
endif()

if (SEMREL_ENABLE_KINEMATIC_RELATIONS)
    set(LIBRARIES
        ${LIBRARIES}
        ${OpenCV_LIBRARIES}
        ${BFL_LIBRARIES}
        )

    set(KINEMATIC_PUBLIC_HEADERS
        KinematicAnalysis/Utils.h

        KinematicAnalysis/FeatureTracking/FeatureTypes.h
        KinematicAnalysis/FeatureTracking/Feature.h
        KinematicAnalysis/FeatureTracking/FeatureDatabase.h
        KinematicAnalysis/FeatureTracking/FeatureTracker.h

        KinematicAnalysis/RigidBodyTracking/RigidBodyState.h
        KinematicAnalysis/RigidBodyTracking/RigidBodyEKF.h
        KinematicAnalysis/RigidBodyTracking/RigidBodyEnvironmentEKF.h
        KinematicAnalysis/RigidBodyTracking/RigidBodyTracker.h

        KinematicAnalysis/JointTracking/BFL.h
        KinematicAnalysis/JointTracking/JointFilter.h
        KinematicAnalysis/JointTracking/DisconnectedJointFilter.h
        KinematicAnalysis/JointTracking/PrismaticJointFilter.h
        KinematicAnalysis/JointTracking/RevoluteJointFilter.h
        KinematicAnalysis/JointTracking/RigidJointFilter.h
        KinematicAnalysis/JointTracking/CombinedJointFilter.h
        KinematicAnalysis/JointTracking/MultiJointTracker.h
        )

    set(KINEMATIC_PRIVATE_HEADERS
        KinematicAnalysis/JointTracking/pdf/NonLinearPrismaticMeasurementPdf.h
        KinematicAnalysis/JointTracking/pdf/NonLinearRevoluteMeasurementPdf.h
        )

    set(KINEMATIC_SOURCES
        KinematicAnalysis/Utils.cpp

        KinematicAnalysis/FeatureTracking/FeatureTypes.cpp
        KinematicAnalysis/FeatureTracking/Feature.cpp
        KinematicAnalysis/FeatureTracking/FeatureDatabase.cpp
        KinematicAnalysis/FeatureTracking/FeatureTracker.cpp

        KinematicAnalysis/RigidBodyTracking/RigidBodyState.cpp
        KinematicAnalysis/RigidBodyTracking/RigidBodyEKF.cpp
        KinematicAnalysis/RigidBodyTracking/RigidBodyEnvironmentEKF.cpp
        KinematicAnalysis/RigidBodyTracking/RigidBodyTracker.cpp

        KinematicAnalysis/JointTracking/CombinedJointFilter.cpp

        KinematicAnalysis/JointTracking/JointFilter.cpp
        KinematicAnalysis/JointTracking/DisconnectedJointFilter.cpp
        KinematicAnalysis/JointTracking/PrismaticJointFilter.cpp
        KinematicAnalysis/JointTracking/RevoluteJointFilter.cpp
        KinematicAnalysis/JointTracking/RigidJointFilter.cpp
        KinematicAnalysis/JointTracking/MultiJointTracker.cpp
        KinematicAnalysis/JointTracking/pdf/NonLinearPrismaticMeasurementPdf.cpp
        KinematicAnalysis/JointTracking/pdf/NonLinearRevoluteMeasurementPdf.cpp
        )
endif()

# These headers make up the public interface of the library
# They are installed via "make install" and should not include
# private headers which are only used for implementation.
set(PUBLIC_HEADERS
    # ContactDetection
    ContactDetection/ContactDetection.h
    ContactDetection/ContactGraph.h
    ContactDetection/ContactPoint.h
 
    # Hooks
    Hooks/VisualizerInterface.h
    Hooks/Log.h
 
    # RelationGraph
    RelationGraph/GraphvizWriter.h
    RelationGraph/RelationGraph.h
    RelationGraph/RelationGraphImpl.h
    RelationGraph/VertexEdge.h
  
    # ShapeExtraction
    ShapeExtraction/ShapeExtraction.h
    ShapeExtraction/PointCloudSegments.h

    # TODO: Can we move the RANSAC stuff into the private headers?
    ShapeExtraction/ransac/BoxFitter.h
    ShapeExtraction/ransac/BoxRansac.h
    ShapeExtraction/ransac/CylinderRansac.h
    ShapeExtraction/ransac/SphereRansac.h
    ShapeExtraction/ransac/RansacPCL.h
    ShapeExtraction/ransac/RansacBase.h
    ShapeExtraction/ransac/ShapeErrorFunction.h
    ShapeExtraction/util/PlaneIntersection.h
 
    # Shapes
    Shapes/Box.h
    Shapes/Cylinder.h
    Shapes/EigenTypedefs.h
    Shapes/MeshShape.h
    Shapes/Shape.h
    Shapes/Shapes.h
    Shapes/Sphere.h
    Shapes/TriMesh.h
   
    # SupportAnalysis
    SupportAnalysis/ActReasoning.h
    SupportAnalysis/GeometricReasoning.h
    SupportAnalysis/SupportAnalysis.h
    SupportAnalysis/SupportGraph.h    
    SupportAnalysis/UncertaintyDetection.h
    
    # Visualization
    Visualization/Visualizer.h
    Visualization/ContactDetectionVisualizer.h
    Visualization/BoxRansacVisualizer.h
    Visualization/SegmentColors.h
    Visualization/SupportAnalysisVisualizer.h

    ${KINEMATIC_PUBLIC_HEADERS}
)

set(HEADERS
    # ContactDetection
    ContactDetection/BulletRigidBody.h
    ContactDetection/BulletWorld.h
    
    # ShapeExtraction
    ShapeExtraction/util/Histogram.h
    ShapeExtraction/util/SoftMinMax.h
    
    # Shapes
    Shapes/utils/LineIntersection.h
   
    # SupportAnalysis
    SupportAnalysis/SupportPolygon.h

    ${KINEMATIC_PRIVATE_HEADERS}

    ${PUBLIC_HEADERS}
)

set(SOURCES
    # ContactDetection
    ContactDetection/BulletRigidBody.cpp
    ContactDetection/BulletWorld.cpp
    ContactDetection/ContactDetection.cpp
    ContactDetection/ContactGraph.cpp
    ContactDetection/ContactPoint.cpp
    
    # Hooks
    Hooks/Log.cpp
    Hooks/VisualizerInterface.cpp
    
    # RelationGraph
    RelationGraph/GraphvizWriter.cpp
    RelationGraph/RelationGraph.cpp
    RelationGraph/VertexEdge.cpp
    
    # ShapeExtraction
    ShapeExtraction/ShapeExtraction.cpp
    ShapeExtraction/PointCloudSegments.cpp
    ShapeExtraction/ransac/BoxFitter.cpp
    ShapeExtraction/ransac/BoxRansac.cpp
    ShapeExtraction/ransac/CylinderRansac.cpp
    ShapeExtraction/ransac/SphereRansac.cpp
    ShapeExtraction/ransac/RansacPCL.cpp
    ShapeExtraction/ransac/RansacBase.cpp
    ShapeExtraction/ransac/ShapeErrorFunction.cpp
    ShapeExtraction/util/Histogram.cpp
    ShapeExtraction/util/PlaneIntersection.cpp
    ShapeExtraction/util/SoftMinMax.cpp
    
    # Shapes
    Shapes/Box.cpp
    Shapes/Cylinder.cpp
    Shapes/MeshShape.cpp
    Shapes/Shape.cpp
    Shapes/Sphere.cpp
    Shapes/TriMesh.cpp
    Shapes/utils/LineIntersection.cpp
    
    # SupportAnalysis
    SupportAnalysis/ActReasoning.cpp
    SupportAnalysis/GeometricReasoning.cpp
    SupportAnalysis/SupportAnalysis.cpp
    SupportAnalysis/SupportGraph.cpp
    SupportAnalysis/SupportPolygon.cpp
    SupportAnalysis/UncertaintyDetection.cpp
    
    # Visualization
    Visualization/Visualizer.cpp
    Visualization/ContactDetectionVisualizer.cpp
    Visualization/BoxRansacVisualizer.cpp
    Visualization/SegmentColors.cpp
    Visualization/SupportAnalysisVisualizer.cpp

    ${KINEMATIC_SOURCES}
)

add_library(${TARGET_NAME} SHARED ${SOURCES} ${HEADERS})
target_link_libraries(${TARGET_NAME} ${LIBRARIES})
set_target_properties(${TARGET_NAME} PROPERTIES PUBLIC_HEADER "${PUBLIC_HEADERS}")


install(TARGETS ${TARGET_NAME}
    EXPORT ${TARGET_NAME}Targets
    RUNTIME DESTINATION "${INSTALL_BIN_DIR}" COMPONENT bin
    LIBRARY DESTINATION "${INSTALL_LIB_DIR}" COMPONENT shlib
    PUBLIC_HEADER DESTINATION "${INSTALL_INCLUDE_DIR}/${TARGET_NAME}"
    COMPONENT dev
)

