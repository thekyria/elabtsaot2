// How libFuzzer changes an input to make the next one, for the XML formats.
// Changing random bytes, as it does by itself, mostly gives files that are not
// XML, which the importers reject at once. Most changes made here keep the
// file XML: another value in an element, or an element repeated or left out.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <random>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// libFuzzer's own changes
extern "C" size_t LLVMFuzzerMutate(uint8_t* data, size_t size, size_t maxSize);

namespace {

// Numbers at the limits of the types the importers store them in, others that a
// number field should survive, and numbers that XML allows to be written oddly
constexpr std::array<std::string_view, 19> values{
    "0", "1", "2", "3", "-1", "0.5", "-0.000000000001", "2147483647",
    "2147483648", "-2147483648", "4294967295", "4294967296",
    "99999999999999999999", "-99999999999999999999", "true", "",
    "1<!-- -->2", "<![CDATA[1]]>", "&#49;"};

struct Element {
  size_t begin;      // of <name>
  size_t textBegin;  // what is between the tags
  size_t textEnd;
  size_t end;        // after </name>
};

// The elements of xml that have a start tag without attributes and an end tag
std::vector<Element> findElements(std::string const& xml) {
  std::vector<Element> found;
  for (size_t begin = xml.find('<'); begin != std::string::npos;
       begin = xml.find('<', begin + 1)) {
    size_t const close = xml.find('>', begin);
    if (close == std::string::npos) break;
    std::string const name = xml.substr(begin + 1, close - begin - 1);
    if (name.empty() || name.find_first_of("/?! <") != std::string::npos)
      continue;
    std::string const endTag = "</" + name + ">";
    size_t const textEnd = xml.find(endTag, close);
    if (textEnd != std::string::npos)
      found.push_back({begin, close + 1, textEnd, textEnd + endTag.size()});
  }
  return found;
}

}  // namespace

extern "C" size_t LLVMFuzzerCustomMutator(uint8_t* data, size_t size,
                                          size_t maxSize, unsigned int seed) {
  std::minstd_rand random(seed);
  auto const below = [&random](size_t n) { return random() % n; };

  std::span<uint8_t const> const input(data, size);
  std::string xml(input.begin(), input.end());
  std::vector<Element> const elements = findElements(xml);
  if (elements.empty() || below(4) == 0)
    return LLVMFuzzerMutate(data, size, maxSize);

  Element const& one = elements[below(elements.size())];
  bool const hasChildren = xml.find('<', one.textBegin) < one.textEnd;
  if (!hasChildren && below(8) != 0) {
    // Another value: a special one, or that of another element
    std::string value(values.at(below(values.size())));
    Element const& other = elements[below(elements.size())];
    if (below(2) == 0 && xml.find('<', other.textBegin) >= other.textEnd)
      value = xml.substr(other.textBegin, other.textEnd - other.textBegin);
    xml.replace(one.textBegin, one.textEnd - one.textBegin, value);
  } else if (below(2) == 0) {
    xml.insert(one.end, xml.substr(one.begin, one.end - one.begin));
  } else {
    xml.erase(one.begin, one.end - one.begin);
  }

  if (xml.empty() || xml.size() > maxSize)
    return LLVMFuzzerMutate(data, size, maxSize);
  std::copy(xml.begin(), xml.end(), data);
  return xml.size();
}
