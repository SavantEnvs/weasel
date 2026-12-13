// One translation unit holding weasel's IPC response parser (WeaselIPC/), built on Linux
// against the Win32 shim in mayhem/shim. A unity build is needed because include/WeaselUtility.h
// defines EscapeChar<> static members in a header without `inline`: separate TUs give
// "multiple definition" at link time. PipeChannel.cpp / WeaselClientImpl.cpp (named pipes)
// are deliberately left out — they are Win32-only transport, not parsing.
#include "../WeaselIPC/ResponseParser.cpp"
#include "../WeaselIPC/Deserializer.cpp"
#include "../WeaselIPC/ActionLoader.cpp"
#include "../WeaselIPC/Committer.cpp"
#include "../WeaselIPC/ContextUpdater.cpp"
#include "../WeaselIPC/Configurator.cpp"
#include "../WeaselIPC/Styler.cpp"
