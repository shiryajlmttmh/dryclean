#pragma once

#include <QPointer>

class QApplication;
class QStyle;

class ControlStyleOwner {
public:
    ControlStyleOwner() = default;
    ControlStyleOwner(const ControlStyleOwner&) = delete;
    ControlStyleOwner& operator=(const ControlStyleOwner&) = delete;
    ~ControlStyleOwner();

    void install(QApplication& app);

private:
    QPointer<QStyle> style_;
};
