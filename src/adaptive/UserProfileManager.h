#pragma once

namespace flowdictate::adaptive {

class UserProfileManager {
public:
    UserProfileManager();
    ~UserProfileManager();

    bool load();
    bool save();
};

} // namespace flowdictate::adaptive
