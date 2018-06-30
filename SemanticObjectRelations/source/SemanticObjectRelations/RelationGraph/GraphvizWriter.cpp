#include "GraphvizWriter.h"

namespace semrel 
{

GraphvizWriterMode operator|(GraphvizWriterMode lhs, GraphvizWriterMode rhs)
{
    return static_cast<GraphvizWriterMode>(static_cast<int>(lhs) | static_cast<int>(rhs));
}

GraphvizWriterMode operator&(GraphvizWriterMode lhs, GraphvizWriterMode rhs)
{
    return static_cast<GraphvizWriterMode>(static_cast<int>(lhs) & static_cast<int>(rhs));
}

bool hasFlag(GraphvizWriterMode mode, GraphvizWriterMode flag)
{
    return (mode & flag) == flag;
}

}
