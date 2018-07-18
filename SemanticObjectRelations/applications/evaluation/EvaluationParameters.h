#pragma once

#include <string>
#include <vector>
#include <stdexcept>

class ParameterParsingError : public std::runtime_error
{
    using std::runtime_error::runtime_error;
};


class EvaluationParameters
{
public:
    
    static std::vector<EvaluationParameters> loadParameters(const std::string& filename);
    
    EvaluationParameters();
    EvaluationParameters(const std::string& name = "",
                         float angleMax = 0, 
                         bool verticalSepplaneSupport = false, 
                         bool uncertaintyDetection = false);

    void setParameter(const std::string& name, const std::string& value, int lineNr);
    
    std::string getName() const;
    void setName(const std::string& value);
    
    float getAngleMax() const;
    void setAngleMax(float value);
    
    bool getVerticalSepplaneSupport() const;
    void setVerticalSepplaneSupport(bool value);
    
    bool getUncertaintyDetection() const;
    void setUncertaintyDetection(bool value);

    
private:
    
    std::string name;
    
    float angleMax = 0;
    bool verticalSepplaneSupport = false;
    bool uncertaintyDetection = false;
    
};
