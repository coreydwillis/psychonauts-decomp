// Time measurement of a block. It does nothing in this build, but its names remain: they are the
// original names of the steps of a frame. Class and member names are provisional.
#ifndef PROFILE_SCOPE_H
#define PROFILE_SCOPE_H

struct EProfileGroup {
    int m_0;                        // never used
};

class EProfileScope {
public:
    EProfileScope(const char *name, EProfileGroup *group);
    ~EProfileScope();
};

#endif
