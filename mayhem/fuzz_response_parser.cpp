// libFuzzer harness for weasel::ResponseParser — the parser the weasel IPC client
// (WeaselTSF, via WeaselClientImpl::GetResponseData) runs over each response read from the
// server's named pipe. The pipe carries UTF-16LE text; the input bytes are taken as UTF-16LE
// code units and widened to wchar_t (32-bit on Linux). All five output pointers are non-null,
// as in the real caller (WeaselClientImpl), so every deserializer (action, commit, ctx,
// status, config, style) is reachable.
#include <windows.h>
#include <ResponseParser.h>
#include <WeaselIPCData.h>
#include <boost/archive/archive_exception.hpp>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  std::vector<wchar_t> buf;
  buf.reserve(size / 2 + 1);
  for (size_t i = 0; i + 1 < size; i += 2)
    buf.push_back((wchar_t)(data[i] | (data[i + 1] << 8)));
  if (buf.empty())
    return 0;
  std::wstring commit;
  weasel::Context ctx;
  weasel::Status status;
  weasel::Config config;
  weasel::UIStyle style;
  weasel::ResponseParser parser(&commit, &ctx, &status, &config, &style);
  try {
    parser(buf.data(), (UINT)buf.size());
  } catch (const boost::archive::archive_exception&) {
    // ContextUpdater::_StoreCand and Styler::Store construct boost::archive::text_wiarchive
    // outside TryDeserialize's try block, so a malformed archive *header* escapes the parser
    // as archive_exception (the error class upstream means to handle). Catch only that class
    // so the fuzzer keeps exploring past it; any other exception still aborts.
  }
  return 0;
}
