// Functional known-answer tests for weasel::ResponseParser (the IPC response parser).
// Cases 1-4 follow upstream's test/TestResponseParser (which only builds on Windows and still
// uses the pre-boost-archive candidate format); the rest round-trip the current wire format
// that RimeWithWeaselHandler::_Respond writes (boost text_woarchive payloads for ctx.cand
// and style). Prints "ok <name>" / "FAIL <name>" per case and a final
// "SUMMARY passed=<n> failed=<m>" line that mayhem/test.sh parses.
//
// With `--dump-seeds <dir>` it also writes each request as a UTF-16LE file (the fuzzer's
// input encoding) to seed the corpus.
#include "weasel_ipc_unity.cpp"
#include <boost/archive/text_woarchive.hpp>
#include <cstdio>
#include <fstream>
#include <sstream>

using namespace weasel;

static int g_pass = 0, g_fail = 0;
static const char* g_dump = nullptr;
static int g_seed = 0;

static void check(bool ok, const char* name) {
  if (ok) {
    ++g_pass;
    std::printf("ok %s\n", name);
  } else {
    ++g_fail;
    std::printf("FAIL %s\n", name);
  }
}

static void dump(const std::wstring& resp) {
  if (!g_dump)
    return;
  char path[4096];
  std::snprintf(path, sizeof path, "%s/seed_%02d", g_dump, ++g_seed);
  std::ofstream f(path, std::ios::binary);
  for (wchar_t c : resp) {
    unsigned u = (unsigned)c;
    if (u > 0xFFFF) {  // encode as a UTF-16 surrogate pair
      u -= 0x10000;
      unsigned hi = 0xD800 + (u >> 10), lo = 0xDC00 + (u & 0x3FF);
      f.put((char)(hi & 0xFF)).put((char)(hi >> 8));
      f.put((char)(lo & 0xFF)).put((char)(lo >> 8));
    } else {
      f.put((char)(u & 0xFF)).put((char)(u >> 8));
    }
  }
}

struct Out {
  std::wstring commit;
  Context ctx;
  Status status;
  Config config;
  UIStyle style;
};

static bool parse(const std::wstring& resp, Out& o) {
  dump(resp);
  std::vector<wchar_t> buf(resp.begin(), resp.end());
  ResponseParser parser(&o.commit, &o.ctx, &o.status, &o.config, &o.style);
  return parser(buf.data(), (UINT)buf.size());
}

template <class T>
static std::wstring archive(const T& t) {
  std::wstringstream ss;
  boost::archive::text_woarchive oa(ss);
  oa << t;
  return ss.str();
}

int main(int argc, char** argv) {
  if (argc == 3 && std::string(argv[1]) == "--dump-seeds")
    g_dump = argv[2];

  {  // 1: noop leaves everything empty
    Out o;
    parse(L"action=noop\n", o);
    check(o.commit.empty() && o.ctx.empty(), "noop");
  }
  {  // 2: commit text, '=' inside the value kept; ctx untouched without action=ctx
    Out o;
    o.ctx.aux.str = L"從前的值";
    parse(L"action=commit\ncommit=教這句話上屏=3.14\n", o);
    check(o.commit == L"教這句話上屏=3.14", "commit_value");
    check(o.ctx.aux.str == L"從前的值" && o.ctx.preedit.empty(), "commit_keeps_ctx");
  }
  {  // 3: preedit + aux
    Out o;
    parse(L"action=ctx\nctx.preedit=寫作串=3.14\nctx.aux=sie'zuoh'chuan=3.14\n", o);
    check(o.commit.empty(), "ctx_no_commit");
    check(o.ctx.preedit.str == L"寫作串=3.14" && o.ctx.preedit.attributes.empty(), "ctx_preedit");
    check(o.ctx.aux.str == L"sie'zuoh'chuan=3.14", "ctx_aux");
  }
  {  // 4: preedit cursor attribute
    Out o;
    parse(L"action=commit,ctx\nctx.preedit=候選乙\nctx.preedit.cursor=0,3,2\n", o);
    bool ok = o.ctx.preedit.attributes.size() == 1 &&
              o.ctx.preedit.attributes[0].type == HIGHLIGHTED &&
              o.ctx.preedit.attributes[0].range.start == 0 &&
              o.ctx.preedit.attributes[0].range.end == 3 &&
              o.ctx.preedit.attributes[0].range.cursor == 2;
    check(ok, "preedit_cursor");
  }
  {  // 5: escaped text is unescaped
    Out o;
    parse(L"action=commit,ctx\ncommit=a\\nb\\tc\\\\d\nctx.aux=x\\ty\n", o);
    check(o.commit == L"a\nb\tc\\d", "commit_unescape");
    check(o.ctx.aux.str == L"x\ty", "aux_unescape");
  }
  {  // 6: candidates via boost archive (the current _Respond format)
    CandidateInfo ci;
    ci.candies.resize(3);
    ci.candies[0].str = L"候選甲";
    ci.candies[1].str = escape_string(std::wstring(L"line\nbreak"));
    ci.candies[2].str = L"丙";
    ci.comments.resize(3);
    ci.comments[2].str = L"註";
    ci.labels.resize(3);
    ci.labels[0].str = L"1";
    ci.labels[1].str = L"2";
    ci.labels[2].str = L"3";
    ci.highlighted = 1;
    ci.currentPage = 2;
    ci.totalPages = 5;
    ci.is_last_page = true;
    Out o;
    parse(L"action=ctx\nctx.preedit=hou\nctx.cand=" + archive(ci) + L"\n", o);
    const CandidateInfo& c = o.ctx.cinfo;
    check(c.candies.size() == 3 && c.candies[0].str == L"候選甲" &&
              c.candies[1].str == L"line\nbreak" && c.candies[2].str == L"丙",
          "cand_texts");
    check(c.comments.size() == 3 && c.comments[2].str == L"註" && c.labels.size() == 3 &&
              c.labels[2].str == L"3",
          "cand_labels_comments");
    check(c.highlighted == 1 && c.currentPage == 2 && c.totalPages == 5 && c.is_last_page,
          "cand_paging");
  }
  {  // 7: status fields
    Out o;
    parse(L"action=status\nstatus.schema_id=luna_pinyin\nstatus.ascii_mode=1\n"
          L"status.composing=0\nstatus.disabled=1\nstatus.full_shape=1\n",
          o);
    check(o.status.schema_id == L"luna_pinyin", "status_schema");
    check(o.status.ascii_mode && !o.status.composing && o.status.disabled && o.status.full_shape,
          "status_flags");
  }
  {  // 8: config, and deserializers stay inactive unless named in action=
    Out o;
    parse(L"action=config\nconfig.inline_preedit=1\nstatus.ascii_mode=1\n", o);
    check(o.config.inline_preedit, "config_inline_preedit");
    check(!o.status.ascii_mode, "inactive_deserializer_ignored");
  }
  {  // 9: style via boost archive
    UIStyle s;
    s.font_face = L"Noto Sans CJK";
    s.font_point = 17;
    s.layout_type = UIStyle::LAYOUT_HORIZONTAL;
    s.inline_preedit = true;
    s.candidate_abbreviate_length = 30;
    Out o;
    parse(L"action=style\nstyle=" + archive(s) + L"\n", o);
    check(o.style.font_face == L"Noto Sans CJK" && o.style.font_point == 17 &&
              o.style.layout_type == UIStyle::LAYOUT_HORIZONTAL && o.style.inline_preedit &&
              o.style.candidate_abbreviate_length == 30,
          "style_roundtrip");
  }
  {  // 10: parsing stops at a "." line
    Out o;
    parse(L"action=commit\ncommit=first\n.\ncommit=second\n", o);
    check(o.commit == L"first", "stop_at_dot");
  }
  {  // 11: everything at once, the way the server answers a keystroke
    CandidateInfo ci;
    ci.candies.resize(1);
    ci.candies[0].str = L"字";
    ci.labels.resize(1);
    UIStyle s;
    s.font_point = 12;
    Out o;
    parse(L"action=commit,ctx,status,config,style\ncommit=上屏\nctx.preedit=zi\n"
          L"ctx.preedit.cursor=0,2,2\nctx.cand=" + archive(ci) +
              L"\nstatus.schema_id=cangjie5\nconfig.inline_preedit=0\nstyle=" + archive(s) +
              L"\n.\n",
          o);
    check(o.commit == L"上屏" && o.ctx.preedit.str == L"zi" && o.ctx.cinfo.candies.size() == 1 &&
              o.ctx.cinfo.candies[0].str == L"字" && o.status.schema_id == L"cangjie5" &&
              !o.config.inline_preedit && o.style.font_point == 12,
          "full_response");
  }

  std::printf("SUMMARY passed=%d failed=%d\n", g_pass, g_fail);
  return g_fail ? 1 : 0;
}
