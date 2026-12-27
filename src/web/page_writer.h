/*
 * Ulanzi UniversalMesh
 * © 2026 PD2EMC · Built on UniversalMesh by Joerg Stephan, PD8JO
 *
 * Free for everyone, no commercial use without the written consent of PD2EMC.
 * See LICENSE: https://github.com/javastraat/ulanzi-espnow
 */
#pragma once
// Sends an HTML page while it is being built, so that it never has to fit in memory as a whole.
// Use it like a String: html += "...". The page is complete when the PageWriter goes out of scope.

#include "../globals.h"

class PageWriter {
public:
  PageWriter() {
    _buf.reserve(SIZE);
    webServer.setContentLength(CONTENT_LENGTH_UNKNOWN);
    webServer.send(200, "text/html", "");
  }
  ~PageWriter() {
    flush();
    webServer.sendContent("", 0);   // end of the page
  }
  void operator+=(const char* s)   { add(s, strlen(s)); }
  void operator+=(const String& s) { add(s.c_str(), s.length()); }

private:
  static constexpr size_t SIZE = 1400;
  String _buf;

  void flush() {
    if (_buf.length()) webServer.sendContent(_buf.c_str(), _buf.length());
    _buf = "";
  }
  void add(const char* s, size_t n) {
    if (_buf.length() + n > SIZE) flush();
    if (n > SIZE) webServer.sendContent(s, n);   // large texts go straight from flash
    else          _buf.concat(s, n);
  }
};
