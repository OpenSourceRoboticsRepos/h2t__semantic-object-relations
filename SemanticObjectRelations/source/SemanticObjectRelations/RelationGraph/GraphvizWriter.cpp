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
    
    bool operator&&(GraphvizWriterMode lhs, bool rhs) 
    { 
        return static_cast<int>(lhs) && rhs; 
    }
    
    bool operator&&(bool lhs, GraphvizWriterMode rhs) 
    { 
        return lhs && rhs; 
    }
    
    bool operator!(GraphvizWriterMode m) 
    { 
        return !static_cast<int>(m); 
    }

}
