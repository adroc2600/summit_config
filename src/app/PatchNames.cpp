#include "PatchNames.h"

namespace summit {
using namespace juce;
namespace {
constexpr auto factoryFile = "summit-factory-v1.json";
constexpr auto labelsFile = "summit-labels-v1.json";
constexpr auto appendix = "https://userguides.novationmusic.com/api/v2/help_center/en-gb/articles/25003993283986.json";
constexpr int maxBytes = 2 * 1024 * 1024;

int position(bool multi, PatchSlot s) {
    return (multi ? 512 : 0) + (s.bank-1)*128 + s.number;
}

bool validName(const String& s) {
    return s.length() <= 64 && !s.containsAnyOf("\r\n\t");
}
}

PatchNames::PatchNames(File directory) : folder(std::move(directory)) {
    static constexpr const char* builtIn[] {
#include "Factory.inc"
    };
    static_assert(std::size(builtIn)==std::tuple_size_v<Names>);
    for (size_t i=0;i<factory.size();++i) factory[i]=String::fromUTF8(builtIn[i]);
    if (folder==File{}) return;
    read(folder.getChildFile(factoryFile),factory,false);
    read(folder.getChildFile(labelsFile),labels,true);
}

String PatchNames::lookup(bool multi, PatchSlot slot) const {
    if (!slot.valid()) return {};
    const auto i=position(multi,slot);
    return labels[i].isEmpty() ? factory[i] : labels[i];
}

bool PatchNames::custom(bool multi, PatchSlot slot) const {
    return slot.valid() && labels[position(multi,slot)].isNotEmpty();
}

bool PatchNames::label(bool multi, PatchSlot slot, String name) {
    if (!slot.valid() || !validName(name)) return false;
    labels[position(multi,slot)]=name.trim();
    return folder!=File{} && write(folder.getChildFile(labelsFile),labels);
}

bool PatchNames::write(const File& file, const Names& names) {
    Array<var> values;
    for (auto& name:names) values.add(name);
    return file.getParentDirectory().createDirectory().wasOk()
        && file.replaceWithText(JSON::toString(var(values),true));
}

void PatchNames::read(const File& file, Names& names, bool allowEmpty) {
    if (file.getSize()<=0 || file.getSize()>maxBytes) return;
    const auto json=JSON::parse(file);
    auto* values=json.getArray();
    if (!values || values->size()!=int(names.size())) return;
    for (const auto& v:*values)
        if (!v.isString() || !validName(v.toString()) || (!allowEmpty && v.toString().trim().isEmpty())) return;
    for (int i=0;i<values->size();++i) names[i]=(*values)[i].toString();
}

// Only accept the four explicitly headed pairs of banks in Novation's
// "List of factory patches with designer credits". Reject a partial/shifted list.
std::optional<PatchNames::Names> PatchNames::parse(const String& json) {
    const auto article=JSON::parse(json)["article"];
    if (article["id"].toString()!="25003993283986") return {};
    auto body=article["body"].toString().fromFirstOccurrenceOf("List of factory patches with designer credits",false,true);
    Names result;
    for (int pair=0;pair<4;++pair) {
        auto table=body.fromFirstOccurrenceOf("<thead>",false,false).upToFirstOccurrenceOf("</table>",false,false);
        body=body.fromFirstOccurrenceOf("</table>",false,false);
        if (table.isEmpty() || table.contains("<!")) return {};
        const auto header=table.upToFirstOccurrenceOf("</thead>",false,false);
        const String prefix=pair<2 ? "Single Patches" : "Multi Patches";
        const int bank=1+2*(pair%2);
        auto title=[&](int b){return prefix+String::fromUTF8(" – Bank ")+String::charToString("ABCD"[b-1]);};
        if (header.indexOf(title(bank))<0 || header.indexOf(title(bank+1))<=header.indexOf(title(bank))) return {};
        auto rows=XmlDocument::parse(table.fromFirstOccurrenceOf("<tbody>",true,false)
                                         .upToFirstOccurrenceOf("</tbody>",true,false));
        if (!rows || rows->getNumChildElements()!=129) return {};
        int number=-1;
        for (auto* row:rows->getChildIterator()) {
            if (!row->hasTagName("tr") || row->getNumChildElements()!=(number<0 ? 4:5)) return {};
            auto cell=[&](int index){return row->getChildElement(index)->getAllSubText().trim();};
            if (number<0) {
                if (cell(0)!="Patch Name" || cell(2)!="Patch Name") return {};
            } else {
                if (cell(0)!=String(number)) return {};
                for (int column=0;column<2;++column) {
                    const auto name=cell(1+2*column);
                    if (!validName(name) || name.isEmpty()) return {};
                    result[position(pair>=2,{bank+column,number})]=name;
                }
            }
            ++number;
        }
    }
    return result;
}

void PatchNames::fetch() {
    if (loading()) return;
    download=std::async(std::launch::async,[]() -> std::optional<Names> {
        int status=0;
        auto input=URL(appendix).createInputStream(URL::InputStreamOptions(URL::ParameterHandling::inAddress)
            .withConnectionTimeoutMs(8000).withNumRedirectsToFollow(0).withStatusCode(&status));
        if (!input || status!=200) return {};
        MemoryOutputStream data;
        if (data.writeFromInputStream(*input,maxBytes+1)>maxBytes) return {};
        return parse(data.toUTF8());
    });
}

String PatchNames::poll() {
    if (!loading() || download.wait_for(std::chrono::seconds(0))!=std::future_status::ready) return {};
    try {
        if (auto names=download.get()) {
            factory=std::move(*names);
            if (folder==File{} || !write(folder.getChildFile(factoryFile),factory))
                return "Factory names loaded for this session. Could not save the cache.";
            return "Novation factory names loaded. Click the patch title to label a custom sound locally.";
        }
    } catch (const std::exception&) {}
    return "Could not read the Novation list. Check your connection or enter a local patch label.";
}

bool PatchNames::test(const File& scratch) {
    PatchNames names(scratch);
    if (names.lookup(false,{1,8})!="Little Grey Bass" || names.lookup(true,{1,8})==names.lookup(false,{1,8})) return false;
    if (!names.label(false,{3,17},"Test Single") || !names.label(true,{3,17},"Test Multi")) return false;
    PatchNames restored(scratch);
    if (restored.lookup(false,{3,17})!="Test Single" || restored.lookup(true,{3,17})!="Test Multi"
        || restored.custom(false,{3,18}) || parse("{}")) return false;
    Names synthetic;
    for (int i=0;i<int(synthetic.size());++i) synthetic[i]="Fixture "+String(i);
    if (!write(scratch.getChildFile(factoryFile),synthetic)) return false;
    PatchNames cached(scratch);
    if (!cached.hasFactory() || cached.lookup(false,{3,17})!="Test Single"
        || !cached.label(false,{3,17},{}) || cached.lookup(false,{3,17})!="Fixture 273"
        || cached.lookup(true,{3,17})!="Test Multi" || cached.lookup(true,{4,127})!="Fixture 1023"
        || !cached.lookup(false,{0,1}).isEmpty() || cached.label(false,{2,128},"Invalid")) return false;
    // A damaged download must leave the complete built-in list usable on startup.
    synthetic.back()="   ";
    if (!write(scratch.getChildFile(factoryFile),synthetic)) return false;
    PatchNames fallback(scratch);
    if (fallback.lookup(false,{1,8})!="Little Grey Bass" || fallback.lookup(true,{3,17})!="Test Multi") return false;
    // Optional local API response for development. Never contact the network in tests.
    const auto path=SystemStats::getEnvironmentVariable("SUMMIT_TEST_APPENDIX",{});
    if (path.isNotEmpty()) {
        const auto text=File(path).loadFileAsString();
        auto parsed=parse(text);
        if (!parsed || parse(text.substring(0,text.length()/2))) return false;
        for (auto& name:*parsed) if (name.isEmpty()) return false;
    }
    return true;
}
}
