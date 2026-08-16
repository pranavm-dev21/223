#pragma once

namespace flowdictate::adaptive {

class DomainClassifier {
public:
    DomainClassifier();
    ~DomainClassifier();

    const char* classify(const char* text) const;
};

} // namespace flowdictate::adaptive
