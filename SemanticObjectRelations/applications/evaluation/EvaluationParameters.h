#pragma once

#include <string>
#include <vector>
#include <stdexcept>


class ParameterParsingError : public std::runtime_error
{
public:
    
    ParameterParsingError(const std::string& msg);
    ParameterParsingError(const std::string& msg, int lineNr, const std::string& line);
    
    virtual const char* what() const noexcept override;
    
    std::string getMsg() const;
    void setMsg(const std::string& value);
    int getLineNr() const;
    void setLineNr(int value);
    std::string getLine() const;
    void setLine(const std::string& value);
    
private:
    
    void updateMessage();
    
    std::string msg = "";
    int lineNr = -1;
    std::string line = "";
    std::string fullMsg = ""; ///< constructed from lineNr and msg. Always up-to-date.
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

    void setParameter(const std::string& name, const std::string& value);
    
    std::string getName() const;
    void setName(const std::string& value);
    
    float getAngleMax() const;
    void setAngleMax(float value);
    
    bool getVerticalSepplaneSupport() const;
    void setVerticalSepplaneSupport(bool value);
    
    bool getUncertaintyDetection() const;
    void setUncertaintyDetection(bool value);

    friend std::ostream& operator<<(std::ostream& os, const EvaluationParameters& ps);
    
    
private:

    static bool parseBool(const std::string& boolString);
    
    
    std::string name;
    
    float angleMax = 0;
    bool verticalSepplaneSupport = false;
    bool uncertaintyDetection = false;
    
};

    std::ostream& operator<<(std::ostream& os, const std::vector<EvaluationParameters>& pss);
