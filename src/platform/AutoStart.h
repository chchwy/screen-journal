#pragma once

class QString;

namespace AutoStart {

bool apply(bool enabled, const QString& applicationPath, QString* errorMessage = nullptr);

}