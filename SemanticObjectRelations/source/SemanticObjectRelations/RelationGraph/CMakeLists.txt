

set(SOURCES_LOCAL
    GraphvizWriter.cpp
    RelationGraph.cpp
    SceneRelation.cpp
)

set(HEADERS_LOCAL
    GraphvizWriter.h
    RelationGraph.h
    SceneRelation.h
)


add_files("${SOURCES_LOCAL}" "${HEADERS_LOCAL}")
