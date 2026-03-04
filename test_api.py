#!/usr/bin/env python3
# .+
# .context    : soapy hackrf-htime driver
# .title      : HTime API test script
# .kind       : python script
# .author     : Fabrizio Pollastri <mxgbot@gmail.com>
# .site       : Revello - Italy
# .creation   : 2026-01-29 
# .copyright  : (c) 2026 Fabrizio Pollastri
# .license    : MIT (see LICENSE file)
# .description
# This script tests the HTime API settings of the hackrf-htime SoapySDR driver.
# It performs GET and SET operations on various HTime parameters and verifies
# their functionality.
# .-


import os
import sys
import time

os.environ.setdefault('SOAPY_SDR_ROOT', '/usr/local/lib/SoapySDR')
# Reduce SoapySDR log noise to keep part outputs separated.
os.environ.setdefault('SOAPY_SDR_LOG_LEVEL', 'ERROR')
# Fixed SoapySDR module path for this environment.
os.environ['SOAPY_SDR_PLUGIN_PATH'] = '/usr/local/lib/SoapySDR/modules0.8'

print('SOAPY_SDR_ROOT=%s' % os.environ.get('SOAPY_SDR_ROOT'), flush=True)
print('SOAPY_SDR_PLUGIN_PATH=%s' % os.environ.get('SOAPY_SDR_PLUGIN_PATH'), flush=True)
print('DEBUG: startup @ %.6f' % time.time(), flush=True)

import SoapySDR

args = {'driver': 'hackrf-htime'}
results = SoapySDR.Device.enumerate(args)
if not results:
    print('No hackrf-htime devices found; exiting.', flush=True)
    sys.exit(0)

print('DEBUG: enumerate results=%s' % results, flush=True)
try:
    dev = SoapySDR.Device(results[0])
except Exception as ex:
    print('DEBUG: Device(results[0]) failed: %s' % ex, flush=True)
    dev_args = {k: results[0][k] for k in results[0].keys()}
    dev_args['driver'] = 'hackrf-htime'
    print('DEBUG: dev_args=%s' % dev_args, flush=True)
    dev = SoapySDR.Device(dev_args)

info = dev.getSettingInfo()
keys = [item.key for item in info]

required_keys = [
    'bias_tx',
    'clkout_enable',
    'hw_sync_mode',
    'htime.divisor_next_pps',
    'htime.divisor_one_pps',
    'htime.trig_delay_next_pps',
    'htime.seconds_now',
    'htime.seconds_next_pps',
    'htime.ticks_now',
    'htime.clk_freq',
    'htime.mcu_clk_sync',
]

missing = [key for key in required_keys if key not in keys]
if missing:
    print('Missing settings: %s' % ', '.join(missing), flush=True)
    sys.exit(1)

print('', flush=True)
print('--- Part 1: Old API tests ---', flush=True)
bias = dev.readSetting('bias_tx')
print('%s = bias_tx' % bias, flush=True)
try:
    try:
        clock_source = dev.getClockSource()
        print('%s = getClockSource()' % clock_source, flush=True)
    except Exception as ex:
        print('getClockSource() failed: %s' % ex, flush=True)

    ant_list = dev.listAntennas(SoapySDR.SOAPY_SDR_RX, 0)
    print('%s = listAntennas(RX)' % ant_list, flush=True)
    if ant_list:
        dev.setAntenna(SoapySDR.SOAPY_SDR_RX, 0, ant_list[0])
        dev.setAntenna(SoapySDR.SOAPY_SDR_TX, 0, ant_list[0])
        print('%s = getAntenna(RX)' % dev.getAntenna(SoapySDR.SOAPY_SDR_RX, 0), flush=True)
        print('%s = getAntenna(TX)' % dev.getAntenna(SoapySDR.SOAPY_SDR_TX, 0), flush=True)

    dev.setSampleRate(SoapySDR.SOAPY_SDR_RX, 0, 8e6)
    dev.setSampleRate(SoapySDR.SOAPY_SDR_TX, 0, 8e6)
    print('%s = getSampleRate(RX)' % dev.getSampleRate(SoapySDR.SOAPY_SDR_RX, 0), flush=True)
    print('%s = getSampleRate(TX)' % dev.getSampleRate(SoapySDR.SOAPY_SDR_TX, 0), flush=True)

    dev.setBandwidth(SoapySDR.SOAPY_SDR_RX, 0, 5e6)
    dev.setBandwidth(SoapySDR.SOAPY_SDR_TX, 0, 5e6)
    print('%s = getBandwidth(RX)' % dev.getBandwidth(SoapySDR.SOAPY_SDR_RX, 0), flush=True)
    print('%s = getBandwidth(TX)' % dev.getBandwidth(SoapySDR.SOAPY_SDR_TX, 0), flush=True)

    dev.setFrequency(SoapySDR.SOAPY_SDR_RX, 0, 'RF', 100e6)
    dev.setFrequency(SoapySDR.SOAPY_SDR_TX, 0, 'RF', 100e6)
    print('%s = getFrequency(RX)' % dev.getFrequency(SoapySDR.SOAPY_SDR_RX, 0, 'RF'), flush=True)
    print('%s = getFrequency(TX)' % dev.getFrequency(SoapySDR.SOAPY_SDR_TX, 0, 'RF'), flush=True)

    dev.setGainMode(SoapySDR.SOAPY_SDR_RX, 0, False)
    dev.setGainMode(SoapySDR.SOAPY_SDR_TX, 0, False)
    print('%s = getGainMode(RX)' % dev.getGainMode(SoapySDR.SOAPY_SDR_RX, 0), flush=True)
    print('%s = getGainMode(TX)' % dev.getGainMode(SoapySDR.SOAPY_SDR_TX, 0), flush=True)

    for name in dev.listGains(SoapySDR.SOAPY_SDR_RX, 0):
        try:
            rng = dev.getGainRange(SoapySDR.SOAPY_SDR_RX, 0, name)
            dev.setGain(SoapySDR.SOAPY_SDR_RX, 0, name, rng.minimum())
            print('%s = getGain(RX,%s)' % (dev.getGain(SoapySDR.SOAPY_SDR_RX, 0, name), name), flush=True)
        except Exception as ex:
            print('get/setGain(RX,%s) failed: %s' % (name, ex), flush=True)

    for name in dev.listGains(SoapySDR.SOAPY_SDR_TX, 0):
        try:
            rng = dev.getGainRange(SoapySDR.SOAPY_SDR_TX, 0, name)
            dev.setGain(SoapySDR.SOAPY_SDR_TX, 0, name, rng.minimum())
            print('%s = getGain(TX,%s)' % (dev.getGain(SoapySDR.SOAPY_SDR_TX, 0, name), name), flush=True)
        except Exception as ex:
            print('get/setGain(TX,%s) failed: %s' % (name, ex), flush=True)

    print('Old API tests completed.', flush=True)
except Exception as ex:
    print('Old API tests failed: %s' % ex, flush=True)

print('', flush=True)
print('--- Part 2: HTime API tests ---', flush=True)
print('', flush=True)

try:
    # GET operations - read current values
    print('=== GET operations (reading current values) ===', flush=True)
    
    seconds_now = dev.readSetting('htime.seconds_now')
    print('%s = htime.seconds_now' % seconds_now, flush=True)
    
    ticks_now = dev.readSetting('htime.ticks_now')
    print('%s = htime.ticks_now' % ticks_now, flush=True)
    
    print('', flush=True)
    
    # SET operations - configure HTime parameters
    print('=== SET operations (configuring HTime) ===', flush=True)
    
    print('htime.divisor_next_pps = 199999999', flush=True)
    dev.writeSetting('htime.divisor_next_pps', str(200000000 - 1))
    
    print('htime.divisor_one_pps = 199999999', flush=True)
    dev.writeSetting('htime.divisor_one_pps', str(200000000 - 1))
    
    print('htime.trig_delay_next_pps = 0', flush=True)
    dev.writeSetting('htime.trig_delay_next_pps', '0')
    
    print('htime.seconds_now = %s' % (int(seconds_now) + 10), flush=True)
    dev.writeSetting('htime.seconds_now', str(int(seconds_now) + 10))
    
    print('htime.seconds_next_pps = %s' % (int(seconds_now) + 20), flush=True)
    dev.writeSetting('htime.seconds_next_pps', str(int(seconds_now) + 20))
    
    print('htime.ticks_now = %s' % (int(ticks_now) + 1000000), flush=True)
    dev.writeSetting('htime.ticks_now', str(int(ticks_now) + 1000000))
    
    print('htime.clk_freq = 200000000', flush=True)
    dev.writeSetting('htime.clk_freq', '200000000')
    
    print('htime.mcu_clk_sync = 0', flush=True)
    dev.writeSetting('htime.mcu_clk_sync', '0')

    print('clkout_enable = 0', flush=True)
    dev.writeSetting('clkout_enable', '0')

    print('hw_sync_mode = 0', flush=True)
    dev.writeSetting('hw_sync_mode', '0')
    
    print('', flush=True)
    
    # Verify SET operations - read back values after setting
    print('=== Verification (reading values after set) ===', flush=True)
    
    seconds_now_after = dev.readSetting('htime.seconds_now')
    print('%s = htime.seconds_now (after set)' % seconds_now_after, flush=True)
    
    ticks_now_after = dev.readSetting('htime.ticks_now')
    print('%s = htime.ticks_now (after set)' % ticks_now_after, flush=True)
    
    print('', flush=True)
    print('HTime API tests completed successfully.', flush=True)
except Exception as ex:
    print('HTime API tests failed: %s' % ex, flush=True)
