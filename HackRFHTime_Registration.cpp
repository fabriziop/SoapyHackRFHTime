/*
 * The MIT License (MIT)
 *
 * Copyright (c) 2015 Wei Jiang
 * Copyright (c) 2015-2017 Josh Blum
 * Copyright (c) 2026 Fabrizio Pollastri <mxgbot@gmail.com>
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
// .title      : HackRF HTime Device Registration
// .kind       : C++ source file
// .author     : Fabrizio Pollastri <mxgbot@gmail.com>
// .site       : Revello - Italy
// .copyright  : (c) 2026 Fabrizio Pollastri
// .license    : MIT (see LICENSE file)
// .description
// Implements device discovery and registration for HackRF devices running
// the HTime firmware extension. Provides enumeration and instantiation of
// hackrf-htime devices through the SoapySDR framework.
// .-

#include "SoapyHackRFHTime.hpp"
#include <SoapySDR/Registry.hpp>

static std::map<std::string, SoapySDR::Kwargs> _cachedResults;

static std::vector<SoapySDR::Kwargs> find_HackRFHTime(const SoapySDR::Kwargs &args)
{
	SoapyHackRFHTimeSession Sess;

	std::vector<SoapySDR::Kwargs> results;

	hackrf_device_list_t *list;

	list = hackrf_device_list();
	if (list == nullptr)
	{
		SoapySDR_logf(SOAPY_SDR_ERROR, "hackrf_device_list() failed");
		return results;
	}

	if (list->devicecount > 0) {
	
		for (int i = 0; i < list->devicecount; i++) {
			SoapySDR::Kwargs options;
			options["driver"] = "hackrf-htime";

			const hackrf_usb_board_id usb_board_id = list->usb_board_ids ? list->usb_board_ids[i] : USB_BOARD_ID_INVALID;
			options["device"] = hackrf_usb_board_id_name(usb_board_id);

			const char *serial_ptr = (list->serial_numbers != nullptr) ? list->serial_numbers[i] : nullptr;
			const std::string serial = (serial_ptr != nullptr) ? std::string(serial_ptr) : std::string();
			if (!serial.empty()) options["serial"] = serial;

			//generate a displayable label string
			std::string serial_trim = serial;
			size_t ofs = 0;
			while (ofs < serial_trim.size() and serial_trim[ofs] == '0') ofs++;
			if (ofs < serial_trim.size()) serial_trim = serial_trim.substr(ofs);
			if (serial_trim.empty()) serial_trim = "unknown";
			char label_str[128];
			sprintf(label_str, "%s #%d %s", options["device"].c_str(), i, serial_trim.c_str());
			options["label"] = label_str;

			//filter based on serial and idx
			const bool serialMatch = args.count("serial") == 0 or (options.count("serial") != 0 and args.at("serial") == options["serial"]);
			const bool idxMatch = args.count("hackrf-htime") == 0 or std::stoi(args.at("hackrf-htime")) == i;
			if (serialMatch and idxMatch)
			{
				results.push_back(options);
				if (!serial.empty()) _cachedResults[serial] = options;
			}
		
		}
	
	}

	hackrf_device_list_free(list);

	//fill in the cached results for claimed handles
	for (const auto &serial : HackRF_getClaimedSerials())
	{
		if (_cachedResults.count(serial) == 0) continue;
		if (args.count("serial") != 0 and args.at("serial") != serial) continue;
		results.push_back(_cachedResults.at(serial));
	}

	return results;
}

static SoapySDR::Device *make_HackRFHTime(const SoapySDR::Kwargs &args)
{
    return new SoapyHackRFHTime(args);
}

static SoapySDR::Registry register_hackrf_htime("hackrf-htime", &find_HackRFHTime, &make_HackRFHTime, SOAPY_SDR_ABI_VERSION);
