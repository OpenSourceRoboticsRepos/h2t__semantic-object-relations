#include "EvaluationParameters.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <memory>
#include <algorithm>

void ltrim(std::string& s)
{
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), [](int ch) {
        return !std::isspace(ch);
    }));
}
void rtrim(std::string& s)
{
    s.erase(std::find_if(s.rbegin(), s.rend(), [](int ch) {
        return !std::isspace(ch);
    }).base(), s.end());
}

void trim(std::string& s)
{
    ltrim(s);
    rtrim(s);
}


std::vector<EvaluationParameters> EvaluationParameters::loadParameters(
        const std::string& filename)
{
    std::vector<EvaluationParameters> parameterSets;
    
    std::ifstream file(filename);
    
    EvaluationParameters currentParams("");
    
    int lineNr = 0;
    std::string line;
    
    while (std::getline(file, line))
    {
        if (line.empty() || line.front() == '#')
        {
            continue;
        }
        
        if (line.substr(0, 3) == "---")
        {
            // new set
            if (!currentParams.name.empty())
            {
                // store current params
                parameterSets.push_back(currentParams);
            }
            std::string name = line.substr(3, line.length());
            trim(name);
            currentParams.setName(name);
        }
        else
        {
            // parse assignment
            std::size_t indexOfAssignemnt = line.find('=');
            todo
            
            // (attempt to) parse the parameter
            
            //currentParams.setParameter();
        }
        
        ++lineNr;
    }
    
    return parameterSets;
}

EvaluationParameters::EvaluationParameters()
{
}

EvaluationParameters::EvaluationParameters(
        const std::string& name, 
        float angleMax, bool verticalSepplaneSupport, bool uncertaintyDetection) :
    name(name),
    angleMax(angleMax), 
    verticalSepplaneSupport(verticalSepplaneSupport), 
    uncertaintyDetection(uncertaintyDetection)
{
    
}

void EvaluationParameters::setParameter(const std::string& name, const std::string& value, int lineNr)
{
    if (name == "angle_max")
    {
        angleMax = std::stof(value);
    }
    else if(name == "vertical_sepplane_support")
    {
        if (value == "true" || value == "1")
        {
            verticalSepplaneSupport = true;
        }
        else if (value == "false" || value == "0")
        {
            verticalSepplaneSupport = false;
        }
        else
        {
            std::stringstream ss;
            ss << "[line " << lineNr << "]" 
               << "Could not parse '" << value << "' to bool for parameter '" << name << "'";
            throw ParameterParsingError(ss.str());
        }
    }
    else if (name == "uncertainty_detection") 
    {
        if (value == "true" || value == "1")
        {
            uncertaintyDetection = true;
        }
        else if (value == "false" || value == "0")
        {
            uncertaintyDetection = false;
        }
        else
        {
            std::stringstream ss;
            ss << "[line " << lineNr << "]" 
               << "Could not parse '" << value << "' to bool for parameter '" << name << "'";
            throw ParameterParsingError(ss.str());
        }
    }
    else
    {
        std::stringstream ss;
        ss << "[line " << lineNr << "]" 
           << "Unknown parameter '" << name << "'";
        throw ParameterParsingError(ss.str());
    }
}

float EvaluationParameters::getAngleMax() const
{
    return angleMax;
}

bool EvaluationParameters::getVerticalSepplaneSupport() const
{
    return verticalSepplaneSupport;
}

bool EvaluationParameters::getUncertaintyDetection() const
{
    return uncertaintyDetection;
}

void EvaluationParameters::setAngleMax(float value)
{
    angleMax = value;
}

void EvaluationParameters::setVerticalSepplaneSupport(bool value)
{
    verticalSepplaneSupport = value;
}

void EvaluationParameters::setUncertaintyDetection(bool value)
{
    uncertaintyDetection = value;
}

void EvaluationParameters::setName(const std::string& value)
{
    name = value;
}

std::string EvaluationParameters::getName() const
{
    return name;
}
