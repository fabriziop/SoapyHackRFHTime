/*
 * The MIT License (MIT)
 *
 * Copyright (c) 2015 Josh Blum
 * Copyright (c) 2026 Fabrizio Pollastri
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

// .+
// .context    : soapy hackrf-htime driver
// .title      : HackRF HTime Session Management
// .kind       : C++ source file
// .author     : Fabrizio Pollastri <mxgbot@gmail.com>
// .site       : Revello - Italy
// .copyright  : (c) 2026 Fabrizio Pollastri
// .license    : MIT (see LICENSE file)
// .description
// Manages device sessions for HackRF HTime devices. Handles device opening,
// closing, and session-level operations including hardware initialization
// and cleanup.
// .-

#include "SoapyHackRFHTime.hpp"
#include <SoapySDR/Logger.hpp>
#include <cstdlib>
#include <mutex>

static std::mutex sessionMutex;
static size_t sessionCount = 0;
static bool exitRegistered = false;

static void hackrfExitAtExit(void)
{
    const int ret = hackrf_exit();
    if (ret != HACKRF_SUCCESS)
    {
        SoapySDR::logf(SOAPY_SDR_ERROR, "hackrf_exit() failed -- %s", hackrf_error_name(hackrf_error(ret)));
    }
}

SoapyHackRFHTimeSession::SoapyHackRFHTimeSession(void)
    : SoapyHackRFSession()
{
    // HTime-specific session initialization with atexit handler
    std::lock_guard<std::mutex> lock(sessionMutex);
    
    if (sessionCount == 0)
    {
        if (!exitRegistered)
        {
            std::atexit(hackrfExitAtExit);
            exitRegistered = true;
        }
    }
    sessionCount++;
}

SoapyHackRFHTimeSession::~SoapyHackRFHTimeSession(void)
{
    std::lock_guard<std::mutex> lock(sessionMutex);
    
    sessionCount--;
    // Note: hackrf_exit() is called via atexit handler for HTime variant
}
