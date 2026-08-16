#pragma once

namespace flowdictate::adaptive {

class EditDetector {
public:
    EditDetector();
    ~EditDetector();

    bool analyzeText(const char* text);
};

} // namespace flowdictate::adaptive
