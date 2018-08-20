#include "SegmentColors.h"

using namespace semrel;

std::vector<std::string> SegmentColors::colorCodes = {
    "4DAF4A",
    "E41A1C",
    "377EB8",
    "984EA3",
    "FF7F00",
    "FFFF33",
    "A65628",
    "F781BF",
    "999999",
    "0000FF",
    "FF00FF",
    "00FFF8",
    "00FF00",
    "0065FF",
    "FFFFB4",
    "344401",
    "000044",
    "600029",
    "9E9300",
    "7400B9"
};


SegmentColors::SegmentColors()
{
}

DrawColor SegmentColors::getColor(ShapeID id, float alpha)
{
    DrawColor color = fromHex(getColorCode(id), alpha);
    
    long idl = long(id);
    
    if (idl >= long(colorCodes.size()))
    {
        // handle wrapping
        
        long mult = idl / long(colorCodes.size());
        int dir = mult % 2 == 0 ? +1 : -1; // brighten or darken
        float step = 0.3f;
        
        float factor = 1.f + dir * step * (mult + 1)/2; // e.g 0.7 or 1.1
        
        color.r = std::max(0.f, std::min(1.f, color.r * factor));
        color.g = std::max(0.f, std::min(1.f, color.g * factor));
        color.b = std::max(0.f, std::min(1.f, color.b * factor));
    }
    
    return color;
}

const std::string& SegmentColors::getColorCode(ShapeID id)
{
    return colorCodes.at(std::size_t(id) % colorCodes.size());
}

DrawColor SegmentColors::fromHex(const std::string& hexColor, float alpha)
{
    DrawColor color;
    
    color.r = std::stoi(hexColor.substr(0, 2), nullptr, 16) / 255.f;
    color.g = std::stoi(hexColor.substr(2, 2), nullptr, 16) / 255.f;
    color.b = std::stoi(hexColor.substr(4, 2), nullptr, 16) / 255.f;
    
    color.a = alpha;
    
    return color;
}
