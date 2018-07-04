

set(SOURCES_LOCAL
    GraphvizWriter.cpp
    RelationGraph.cpp
    VertexEdge.cpp
)

set(HEADERS_LOCAL
    GraphvizWriter.h
    RelationGraph.h
    RelationGraphImpl.h
    VertexEdge.h
)


add_files("${SOURCES_LOCAL}" "${HEADERS_LOCAL}")
