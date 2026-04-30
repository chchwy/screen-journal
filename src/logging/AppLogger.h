#pragma once

class QString;

namespace AppLogger {

bool initialize(QString* errorMessage = nullptr);
void shutdown();

}