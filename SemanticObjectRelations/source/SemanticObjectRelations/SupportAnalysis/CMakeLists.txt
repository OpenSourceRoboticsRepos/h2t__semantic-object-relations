

set(SOURCES_LOCAL
    ActReasoning.cpp
    GeometricReasoning.cpp
    SupportAnalysis.cpp
    SupportGraph.cpp
    SupportPolygon.cpp
    UncertaintyDetection.cpp
    VisualizerInterface.cpp
)

set(HEADERS_LOCAL
    ActReasoning.h
    GeometricReasoning.h
    SupportAnalysis.h
    SupportGraph.h
    SupportPolygon.h
    UncertaintyDetection.h
    VisualizerInterface.h
)



add_files("${SOURCES_LOCAL}" "${HEADERS_LOCAL}")
