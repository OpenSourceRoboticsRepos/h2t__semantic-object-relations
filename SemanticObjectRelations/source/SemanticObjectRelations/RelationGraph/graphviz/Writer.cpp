#include "Writer.h"

namespace semrel { namespace graphviz
{

WriterMode operator|(WriterMode lhs, WriterMode rhs)
{
    return static_cast<WriterMode>(static_cast<int>(lhs) | static_cast<int>(rhs));
}

WriterMode operator&(WriterMode lhs, WriterMode rhs)
{
    return static_cast<WriterMode>(static_cast<int>(lhs) & static_cast<int>(rhs));
}

bool hasFlag(WriterMode mode, WriterMode flag)
{
    return (mode & flag) == flag;
}

}}
