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
            if (indexOfAssignemnt == std::string::npos)
            {
                std::stringstream msg;
                msg << "Cannot parse parameter ('=' not found): '" << line << "'";
                throw ParameterParsingError(msg.str(), lineNr, line);
            }
            
            std::string name = line.substr(0, indexOfAssignemnt);
            std::string value = line.substr(indexOfAssignemnt+1, line.size());
            
            trim(name);
            trim(value);
            
            // (attempt to) parse the parameter (may throw)
            try {
                currentParams.setParameter(name, value);
            } catch (ParameterParsingError& e) {
                e.setLineNr(lineNr);
                e.setLine(line);
                throw e;
            }
        }
        
        ++lineNr;
    }
    
    if (!currentParams.getName().empty())
    {
        // store last parameter set
        parameterSets.push_back(currentParams);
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

void EvaluationParameters::setParameter(const std::string& name, const std::string& value)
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
            ss << "Cannot parse '" << value << "' to bool for parameter '" << name << "'";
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
            ss << "Cannot parse '" << value << "' to bool for parameter '" << name << "'";
            throw ParameterParsingError(ss.str());
        }
    }
    else
    {
        std::stringstream ss;
        ss << "Unknown parameter: '" << name << "'";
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

bool EvaluationParameters::parseBool(const std::string& boolString)
{
    if (boolString == "true" || boolString == "1")
    {
        return true;
    }
    else if (boolString == "false" || boolString == "0")
    {
        return false;
    }
    else
    {
        std::stringstream ss;
        ss << "Cannot parse '" << boolString << "' to bool";
        throw ParameterParsingError(ss.str());
    }
}

void EvaluationParameters::setName(const std::string& value)
{
    name = value;
}

std::string EvaluationParameters::getName() const
{
    return name;
}

std::ostream& operator<<(std::ostream& os, const EvaluationParameters& ps)
{
    std::string boolString[2] = { "false", "true" };
    return os << "Evaluation parameters '" << ps.name << "':"
              << "\n\t angleMax = " << ps.angleMax
              << "\n\t verticalSepplaneSupport = " << boolString[ps.verticalSepplaneSupport]
              << "\n\t uncertaintyDetection = " << boolString[ps.uncertaintyDetection];
}

std::ostream& operator<<(std::ostream& os, const std::vector<EvaluationParameters>& pss)
{
    for (const auto& ps : pss)
    {
        os << ps << "\n";
    }
    return os;
}


#include <boost/lexical_cast.hpp>

ParameterParsingError::ParameterParsingError(const std::string& msg) :
    std::runtime_error(msg), msg(msg)
{
    updateMessage();
}

ParameterParsingError::ParameterParsingError(
        const std::string& msg, int lineNr, const std::string& line) :
    std::runtime_error(msg), msg(msg), lineNr(lineNr), line(line)
{
    updateMessage();
}

const char* ParameterParsingError::what() const noexcept
{
    return fullMsg.c_str();
}

int ParameterParsingError::getLineNr() const
{
    return lineNr;
}

void ParameterParsingError::setLineNr(int value)
{
    lineNr = value;
    updateMessage();
}

std::string ParameterParsingError::getMsg() const
{
    return msg;
}

void ParameterParsingError::setMsg(const std::string& value)
{
    msg = value;
    updateMessage();
}

void ParameterParsingError::updateMessage()
{
    std::stringstream ss;
    ss << msg;
    
    if (lineNr >= 0 || !line.empty())
    {
        ss << "\n in line";
        if (lineNr >= 0)
        {
            ss << " " << lineNr;
        }
        if (!line.empty())
        {
            ss << ": '" << line << "'";
        }
    }
    
    fullMsg = ss.str();
}

std::string ParameterParsingError::getLine() const
{
    return line;
}

void ParameterParsingError::setLine(const std::string& value)
{
    line = value;
}

