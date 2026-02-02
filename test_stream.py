#!/usr/bin/env python3
# .+
# .context    : soapy hackrf-htime driver
# .title      : Stream API test script
# .kind       : python script
# .author     : Fabrizio Pollastri <mxgbot@gmail.com>
# .site       : Revello - Italy
# .creation   : 2026-01-29 
# .copyright  : (c) 2026 Fabrizio Pollastri
# .license    : MIT (see LICENSE file)
# .description
# This script tests the Stream API of the hackrf-htime SoapySDR driver.
# It performs RX and TX stream operations with buffer management, error handling,
# and performance measurement aligned to second boundaries.
# .-


import os
import time
# provide sane defaults for SoapySDR plugin lookup when not set externally
# these can be overridden by exporting the env vars before running the script
os.environ.setdefault('SOAPY_SDR_ROOT', '/usr/local/lib/SoapySDR')

# Fixed SoapySDR module path for this environment.
os.environ['SOAPY_SDR_PLUGIN_PATH'] = '/usr/local/lib/SoapySDR/modules0.8'

print('SOAPY_SDR_ROOT=%s' % os.environ.get('SOAPY_SDR_ROOT'), flush=True)
print('SOAPY_SDR_PLUGIN_PATH=%s' % os.environ.get('SOAPY_SDR_PLUGIN_PATH'), flush=True)
print('DEBUG: startup @ %.6f' % time.time(), flush=True)

import SoapySDR
from SoapySDR import * #SOAPY_SDR_* constants
import numpy as np
import time

if __name__ == "__main__":
    # strictly enumerate only `hackrf-htime` devices and fail if none found
    print('DEBUG: before enumerate @ %.6f' % time.time())
    devs = SoapySDR.Device.enumerate(dict(driver="hackrf-htime"))
    print('DEBUG: after enumerate (%d) @ %.6f' % (len(devs), time.time()))
    if len(devs) == 0:
        raise SystemExit("No hackrf-htime devices found")
    # use the first matching device
    dev = devs[0]
    dev_args = {k: dev[k] for k in dev.keys()}

    # instantiate by enumerate results for reliable driver selection
    print('DEBUG: before Device() by enumerate result @ %.6f' % time.time())
    hackrf = SoapySDR.Device(devs[0])
    print('DEBUG: after Device() by enumerate result @ %.6f' % time.time())
    # SWIG may return a tuple proxy; unwrap if necessary
    if isinstance(hackrf, tuple):
        hackrf = hackrf[0]
    print(hackrf)

    hackrf.setSampleRate(SOAPY_SDR_RX, 0, 8e6)
    hackrf.setSampleRate(SOAPY_SDR_TX, 0, 8e6)
    print('DEBUG: sample rates set @ %.6f' % time.time())

    ####################################################################
    #setup both streams at once
    ####################################################################
    print('DEBUG: before setupStream @ %.6f' % time.time())
    rxStream = hackrf.setupStream(SOAPY_SDR_RX, SOAPY_SDR_CF32, [0])
    txStream = hackrf.setupStream(SOAPY_SDR_TX, SOAPY_SDR_CF32, [0])
    print('DEBUG: after setupStream @ %.6f' % time.time())

    print('DEBUG: streams will be activated per-iteration @ %.6f' % time.time())

    # Repeat RX three times, aligning each run to the start of the next second
    rx_samples = 600000
    buff = np.array([0]*1024, np.complex64)
    for i in range(3):
        print('RX iteration %d: will read %d samples' % (i+1, rx_samples))
        # align to next second boundary; activate stream before the boundary so sampling can begin exactly
        start_sec = int(time.time()) + 1
        # ensure stream active before waiting for the boundary
        try:
            hackrf.clearBuffers()
            hackrf.activateStream(rxStream)
        except Exception:
            pass
        sleep_d = start_sec - time.time()
        if sleep_d > 0:
            print('RX iteration %d: sleeping %.6f s until %d' % (i+1, sleep_d, start_sec))
            time.sleep(sleep_d)
        _rx_target = int(rx_samples)
        _rx_start = time.time()
        _remaining = _rx_target
        _timeout_retries = 0
        _max_timeout_retries = 5
        _error_retries = 0
        _max_error_retries = 3
        while _remaining > 0:
            sr = hackrf.readStream(rxStream, [buff], buff.size, timeoutUs=int(1e6))
            # handle positive, zero (timeout), and negative (error) returns
            if sr.ret > 0:
                _remaining -= sr.ret
                _timeout_retries = 0
                _error_retries = 0
            elif sr.ret == 0:
                _timeout_retries += 1
                if _timeout_retries > _max_timeout_retries:
                    print('RX iteration %d: repeated timeout, attempting stream reset' % (i+1))
                    try:
                        hackrf.deactivateStream(rxStream)
                    except Exception:
                        pass
                    try:
                        hackrf.activateStream(rxStream)
                    except Exception as e:
                        raise RuntimeError('Failed to reactivate rxStream after timeouts: %s' % e)
                    _timeout_retries = 0
                else:
                    # short backoff before retrying
                    time.sleep(0.01)
                continue
            else:
                # negative return indicates an error — attempt reset and retry
                _error_retries += 1
                print('RX iteration %d: readStream error ret=%d (retry %d/%d)' % (i+1, sr.ret, _error_retries, _max_error_retries))
                try:
                    hackrf.deactivateStream(rxStream)
                except Exception:
                    pass
                time.sleep(0.02)
                try:
                    hackrf.activateStream(rxStream)
                except Exception as e:
                    print('RX iteration %d: activateStream failed after error: %s' % (i+1, e))
                if _error_retries > _max_error_retries:
                    raise RuntimeError('Persistent readStream error, ret=%d' % (sr.ret,))
                # small backoff before retrying
                time.sleep(0.05)
                continue
        _rx_end = time.time()
        _rx_elapsed = _rx_end - _rx_start
        print('RX iteration %d: done samples=%d elapsed=%.6f s rate=%.2f samp/s' % (i+1, _rx_target, _rx_elapsed, (_rx_target/_rx_elapsed) if _rx_elapsed>0 else 0.0))
        # deactivate to reset stream state for next iteration
        try:
            hackrf.deactivateStream(rxStream)
        except Exception:
            pass

    # Repeat TX three times, aligning each run to the start of the next second
    tx_samples = 100000
    buff = np.array([0]*1024, np.complex64)
    for i in range(3):
        print('TX iteration %d: will write %d samples' % (i+1, tx_samples))
        # align to next second boundary; activate just before boundary
        start_sec = int(time.time()) + 1
        try:
            hackrf.activateStream(txStream)
        except Exception:
            pass
        sleep_d = start_sec - time.time()
        if sleep_d > 0:
            print('TX iteration %d: sleeping %.6f s until %d' % (i+1, sleep_d, start_sec))
            time.sleep(sleep_d)
        _tx_target = int(tx_samples)
        _tx_start = time.time()
        _remaining = _tx_target
        while _remaining != 0:
            size = min(buff.size, _remaining)
            sr = hackrf.writeStream(txStream, [buff], size)
            if not (sr.ret > 0): print("Fail %s, %d"%(sr, _remaining))
            assert(sr.ret > 0)
            _remaining -= sr.ret
        _tx_end = time.time()
        _tx_elapsed = _tx_end - _tx_start
        print('TX iteration %d: done samples=%d elapsed=%.6f s rate=%.2f samp/s' % (i+1, _tx_target, _tx_elapsed, (_tx_target/_tx_elapsed) if _tx_elapsed>0 else 0.0))
        try:
            hackrf.deactivateStream(txStream)
        except Exception:
            pass

    hackrf.deactivateStream(rxStream)
    hackrf.deactivateStream(txStream)

    hackrf.closeStream(rxStream)
    hackrf.closeStream(txStream)
