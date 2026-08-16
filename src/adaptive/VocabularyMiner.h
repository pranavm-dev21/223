#pragma once

namespace flowdictate::adaptive {

class VocabularyMiner {
public:
    VocabularyMiner();
    ~VocabularyMiner();

    void mine(const char* sourceText);
};

} // namespace flowdictate::adaptive
