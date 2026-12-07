// include/cli.h
#pragma once

class DeautherCLI {
public:
    void begin();
    void update();

private:
    void processLine(const char* line);
    char buf_[128]{};
    unsigned int pos_ = 0;
};

extern DeautherCLI cli;
