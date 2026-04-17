/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Nanopb example: encoding and decoding interface test messages.
 * Demonstrates InterfaceTestRequest / InterfaceTestResponse round-trip.
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <string.h>

#include <pb_encode.h>
#include <pb_decode.h>
#include "src/interface_test.pb.h"

LOG_MODULE_REGISTER(interface_test, LOG_LEVEL_DBG);

/* Simulated hardware test - always returns TEST_OK */
static TestResult mock_run_test(InterfaceType iface, uint32_t timeout_ms)
{
	LOG_DBG("[mock] running %s test, timeout=%u ms",
		iface == InterfaceType_I2C    ? "I2C"    :
		iface == InterfaceType_SPI    ? "SPI"    :
		iface == InterfaceType_MODBUS ? "MODBUS" : "UNKNOWN",
		timeout_ms);
	return TestResult_TEST_OK;
}

static bool encode_request(uint8_t *buf, size_t buf_size, size_t *out_len)
{
	/* Populate the request fields */
	InterfaceTestRequest req = InterfaceTestRequest_init_zero;
	req.request_id      = 1;
	req.interface       = InterfaceType_I2C;
	req.test_timeout_ms = 500;
	strncpy(req.target_device, "sensor_0", sizeof(req.target_device) - 1);

	/* Create an output stream backed by the caller's buffer, then encode */
	pb_ostream_t stream = pb_ostream_from_buffer(buf, buf_size);
	bool ok = pb_encode(&stream, InterfaceTestRequest_fields, &req);

	if (!ok) {
		LOG_ERR("Request encode failed: %s", PB_GET_ERROR(&stream));
		return false;
	}

	*out_len = stream.bytes_written;
	LOG_INF("Encoded request: %zu bytes", *out_len);
	return true;
}

static bool decode_and_handle_request(const uint8_t *buf, size_t len,
				      uint8_t *resp_buf, size_t resp_buf_size,
				      size_t *resp_len)
{
	/* Create an input stream from the received buffer, then decode */
	InterfaceTestRequest req = InterfaceTestRequest_init_zero;
	pb_istream_t stream = pb_istream_from_buffer(buf, len);

	if (!pb_decode(&stream, InterfaceTestRequest_fields, &req)) {
		LOG_ERR("Request decode failed: %s", PB_GET_ERROR(&stream));
		return false;
	}

	LOG_INF("Request #%u: test %s via interface %d",
		req.request_id, req.target_device, (int)req.interface);

	/* Run the test and get the result */
	TestResult result = mock_run_test(req.interface, req.test_timeout_ms);

	/* Populate the response based on the request and test outcome */
	InterfaceTestResponse resp = InterfaceTestResponse_init_zero;
	resp.request_id = req.request_id;
	resp.interface  = req.interface;
	resp.result     = result;
	strncpy(resp.device, req.target_device, sizeof(resp.device) - 1);
	strncpy(resp.message,
		result == TestResult_TEST_OK ? "Test passed" : "Test failed",
		sizeof(resp.message) - 1);

	/* Create an output stream and encode the response */
	pb_ostream_t out = pb_ostream_from_buffer(resp_buf, resp_buf_size);
	bool ok = pb_encode(&out, InterfaceTestResponse_fields, &resp);

	if (!ok) {
		LOG_ERR("Response encode failed: %s", PB_GET_ERROR(&out));
		return false;
	}

	*resp_len = out.bytes_written;
	return true;
}

static bool decode_response(const uint8_t *buf, size_t len)
{
	/* Create an input stream and decode the response */
	InterfaceTestResponse resp = InterfaceTestResponse_init_zero;
	pb_istream_t stream = pb_istream_from_buffer(buf, len);

	if (!pb_decode(&stream, InterfaceTestResponse_fields, &resp)) {
		LOG_ERR("Response decode failed: %s", PB_GET_ERROR(&stream));
		return false;
	}

	LOG_INF("Response #%u: device=%s result=%s msg=\"%s\"",
		resp.request_id,
		resp.device,
		resp.result == TestResult_TEST_OK     ? "OK"      :
		resp.result == TestResult_TEST_FAIL    ? "FAIL"    :
		resp.result == TestResult_TEST_TIMEOUT ? "TIMEOUT" : "UNKNOWN",
		resp.message);

	/* Release any dynamically allocated fields */
	pb_release(InterfaceTestResponse_fields, &resp);
	return true;
}

int main(void)
{
	uint8_t req_buf[InterfaceTestRequest_size];
	uint8_t resp_buf[InterfaceTestResponse_size];
	size_t req_len, resp_len;

	LOG_INF("=== nanopb interface test sample ===");

	if (!encode_request(req_buf, sizeof(req_buf), &req_len)) {
		return -1;
	}

	if (!decode_and_handle_request(req_buf, req_len,
				       resp_buf, sizeof(resp_buf), &resp_len)) {
		return -1;
	}

	decode_response(resp_buf, resp_len);

	LOG_INF("=== done ===");
	return 0;
}