#pragma once
#include "Controls.h"

namespace summit::hardware {
using Screen=std::array<String,4>;

inline String choice(int index, std::initializer_list<const char*> choices) {
    return index>=0 && size_t(index)<choices.size() ? String(choices.begin()[index]) : str("—");
}
inline String signedText(int value) { return (value>=0 ? "+" : "")+String(value); }
inline String oledValue(const Session& session,Part part,const MenuField& field) {
    auto value=session.menuValue(part,field);
    if (!value) return str("—");
    auto key=field.field;
    if ((field.menu=="Mod" || field.menu=="FX Mod") && key!="Depth") {
        auto name=matrixLabel(field,*value);
        return name.empty() ? "Code "+String(*value) : str(name);
    }
    const int v=*value;
    if (key=="KeySync" || key=="FadeSync" || key=="Common") return choice(v,{"Off","On"});
    if (key=="Phase" && field.menu=="LFO" && v<=120) return v ? String((v-1)*3) : String("Free");
    if (key=="FltShpMore") return choice(v,{"LP > HP","LP > BP","HP > BP","LP + HP","LP + BP","HP + BP","LP + LP","BP + BP","HP + HP"});
    if (key=="MonoTrig") return choice(v,{"Legato","Re-Trig"});
    if (key=="FadeMode") return choice(v,{"FadeIn","FadeOut","GateIn","GateOut"});
    if (key=="L3Waveform" || key=="L4Waveform") return choice(v,{"Triangle","Saw","Square","S+H"});
    if (key=="FixedNote" && !v) return "Off";
    if (key=="Repeats" && field.menu=="LFO" && !v) return "Off";
    if (key=="Repeats" && field.menu=="Env" && v==127) return "On";
    if (key=="Unison") return String(Session::unisonVoices.at(size_t(v)));
    if (key=="SpreadMode") return choice(v,{"Diverge","Alternt","Diverge2","NoteVal"});
    if (key=="AudioInput") return choice(v,{"Off","PreFilt","PostFilt"});
    if (key=="Type" && field.menu=="Arp/Clock") return choice(v,{"Up","Down","UpDown1","UpDown2","Played","Random","Chord"});
    if (key=="ArpVelMode") return choice(v,{"Rhythm","Played"});
    if (key=="ArpChance") return String(v)+"%";
    if (field.menu=="FX") {
        if (key=="Routing") return choice(v,{"Parallel","D->R->C","D->C->R","R->D->C","R->C->D","C->D->R","C->R->D"});
        if (key=="Mode") return choice(v,{"Chorus","Flanger","Phlanger"});
        if (key=="LR Ratio") return choice(v,{"1/1","4/3","3/4","3/2","2/3","2/1","1/2","3/1","1/3","4/1","1/4"});
        if (key=="TimeMode") return choice(v,{"Normal","Double","Treble","QuadLoFi","HexVLoFi"});
        if (key=="Type") return choice(v,{"Original","CrossFed","Dual"});
        if (key=="Output") return choice(v,{"PreDamp","PostDamp"});
    }
    return field.bias ? signedText(v-field.bias) : String(v);
}

// Four display lines, with the instrument's row selection and page navigation.
// Groups split at hardware page boundaries, including the short envelope pages.
class Oled {
    struct Page { String title; std::vector<const MenuField*> rows; };
    std::vector<Page> pages;
    String section;
    int page=0, row=1;
    bool secondSource=false;
public:
    bool active() const {return section.isNotEmpty();}
    bool patchPage() const {return (section=="Single" || section=="Multi") && page==0;}
    bool patchSelection() const {return patchPage() && (section=="Multi" ? row>=2 : row<=2);}
    static String patchValue(const Session& session,bool bank) {
        if (auto slot=session.displayedSlot()) {
            if (bank) return String::charToString("ABCD"[slot->bank-1]);
            return String(slot->number).paddedLeft('0',3);
        }
        if (!bank && session.program && session.programChannel==session.routing.global)
            return String(*session.program).paddedLeft('0',3);
        return str("—");
    }
    static Screen home(const Session& session,const String& title,int selected=0,std::optional<PatchSlot> preview={}) {
        const bool multi=session.routing.multi;
        const String number=preview ? String(preview->number).paddedLeft('0',3) : patchValue(session,false);
        const String bank=preview ? String::charToString("ABCD"[preview->bank-1]) : patchValue(session,true);
        Screen lines{title.substring(0,16).paddedRight(' ',17)+(multi?"1/4":"1/1"),{},{},{}};
        if (multi) {
            lines[2]="MultiPatch "+number;
            lines[3]="MultiBank  "+bank;
        } else {
            lines[1]="Patch      "+number;
            lines[2]="Bank       "+bank;
            lines[3]="Category   All";
        }
        if (selected==0) selected=multi?2:1;
        if (lines[selected].isNotEmpty()) lines[selected]=lines[selected].paddedRight(' ',19)+">";
        return lines;
    }
    bool matrix() const {return section=="Mod" || section=="FX Mod";}
    bool soundMenu() const {
        return section=="Osc" || section=="Env" || section=="LFO" ||
               section=="Arp/Clock" || section=="Voice" || section=="FX";
    }
    String name() const {return section;}
    int index() const {return page;}
    void close() {section.clear(); pages.clear();}
    void rowSelect(int r) {
        secondSource=matrix() && r==1 && row==1 && !secondSource;
        row=jlimit(1,3,r);
    }
    int size() const {return matrix() ? (section=="Mod" ? 16 : 4) : int(pages.size());}
    void step(int delta) {
        if (page+delta<0 || page+delta>=size()) return;
        page+=delta;
        secondSource=false;
        row=section=="Multi" && page==0 ? 2 : 1;
    }
    void open(String menu,int position=0) {
        section=menu;
        secondSource=false;
        pages.clear();
        page=0;
        row=1;
        if (!matrix()) {
            std::vector<const MenuField*> fields;
            for (const auto& f:menuFields) if (str(f.menu)==menu) fields.push_back(&f);
            size_t next=0;
            auto add=[&](String title,int count) {
                Page p{title,{}};
                while (count-->0 && next<fields.size()) p.rows.push_back(fields[next++]);
                if (!p.rows.empty()) pages.push_back(std::move(p));
            };
            if (menu=="Single" || menu=="Multi") {
                // The name occupies the heading. Row 2 selects the patch number.
                if (!fields.empty() && fields.front()->field=="Name") ++next;
            }
            if (menu=="Multi") {
                row=2;
                // Patch, selected part, levels/split and octaves. Part A and
                // B share the second page and follow the A/B buttons.
                pages={{"MULTI",{nullptr}},{"PART",{}},{"MULTI LEVELS",{}},{"MULTI OCTAVES",{}}};
                for (auto* f:fields) {
                    if (f->group=="Patch" && f->field!="Name") pages[0].rows.push_back(f);
                    if (f->group=="Levels and split") pages[2].rows.push_back(f);
                    if (f->group=="Octaves") pages[3].rows.push_back(f);
                }
            } else if (menu=="Osc") {
                add("OSC COMN 1",3);
                add("OSC COMN 2",3);
                for (int n=1;n<=3;++n) for (int i=0;i<2;++i) add("OSCILLATOR "+String(n),3);
                add("USER WAVES",2);
            } else if (menu=="Env") {
                for (auto title:{"AMP ENVELOPE","MOD ENVELOPE 1","MOD ENVELOPE 2"}) {
                    add(title,2); add(title,3);
                }
                add("ANIMATE 1 ENVS",2); add("ANIMATE 2 ENVS",2);
            } else if (menu=="LFO") {
                for (int n=1;n<=2;++n) for (int count:{3,2,2}) add("LFO "+String(n),count);
                for (int n=3;n<=4;++n) for (int i=0;i<2;++i) add("LFO "+String(n),3);
            } else if (menu=="Voice") {
                for (int count:{2,3,2,3,2}) add("VOICE",count);
            } else if (menu=="Arp/Clock") {
                add("CLOCK",3);
                for (int count:{3,3,2}) add("ARP",count);
            } else if (menu=="FX") {
                add("FX GLOBAL",3);
                for (int count:{3,2}) add("CHORUS",count);
                for (int i=0;i<3;++i) add("DELAY",3);
                for (int count:{3,3,2}) add("REVERB",count);
            } else if (menu=="Settings") {
                // The inventory lists actions separately. Place Go on its
                // corresponding page. Save is a button outside this menu.
                auto action=[&](std::string_view group) -> const MenuField* {
                    for (auto* f:fields) if (f->group==group && f->field=="Go") return f;
                    return nullptr;
                };
                add("SYSTEM",3); add("SYSTEM",3); add("SYNTH",3);
                add("MIDI CHANNEL",3); add("MIDI CONTROL",2); add("MIDI ENABLE",2);
                add("PEDAL SW SENSE",2); add("PEDAL SW MODE",2);
                add("MISC SETTINGS",3);
                pages.push_back({"POT CALIBRATE",{nullptr,nullptr,action("Pot calibration")}});
                add("MISC SETTINGS",2); add("OUTPUT ROUTING",3);
                add("FX ROUTING",2); add("FX SOURCES",2); add("EXTERN. FX DRY",2);
                add("BACKUP",2);
                pages.back().rows.push_back(action("Backup"));
                add("KEYBOARD",2);
                while (next<fields.size() && !fields[next]->group.starts_with("Tuning table")) ++next;
                for (int i=1;i<=16;++i) add("TUNINGTABLE "+String(i),3);
            } else {
                while (next<fields.size()) {
                    auto group=fields[next]->group;
                    int n=1;
                    while (n<3 && next+n<fields.size() && fields[next+n]->group==group) ++n;
                    add(str(group).toUpperCase(),n);
                }
            }
        }
        if (size()) page=jlimit(0,size()-1,position);
        else close();
    }
    const MenuField* selectedField() const {
        if (!active()) return nullptr;
        if (matrix()) {
            auto column=row==3 ? depthColumn : row==2 ? destinationColumn : secondSource ? sourceB : sourceA;
            return matrixFields()[page+(section=="Mod"?0:16)][column];
        }
        const auto& rows=pages[size_t(page)].rows;
        return row<=int(rows.size()) ? rows[size_t(row-1)] : nullptr;
    }
    static String fieldValue(const Session& session,Part part,const MenuField& f,const String& title) {
        if (f.menu=="Save" && f.field=="Name") return title;
        if (f.menu=="Settings" && f.group=="MIDI") {
            auto suffix=session.channelStatus()==ChannelRead::received ? "" : " app";
            if (f.field=="Globl Chan") return String(session.routing.global)+suffix;
            if (f.field=="PartA Chan") return String(session.routing.a)+suffix;
            if (f.field=="PartB Chan") return String(session.routing.b)+suffix;
        }
        return oledValue(session,part,f);
    }
    // The endless encoder has no independent position. Resolve exactly the
    // row that Page, Row and Value are acting on, including both matrix inputs.
    String selectedValue(const Session& session,Part part,const String& title) const {
        if (!active()) return patchValue(session,false);
        if (auto* field=selectedField()) {
            if (patchPage()) {
                if (field->field=="Category") return "All";
                return patchValue(session,field->field=="Bank");
            }
            return fieldValue(session,part,*field,title);
        }
        if (section=="Multi" && page==1 && row==3) return "All";
        return str("—");
    }
    bool select(const MenuField& field) {
        if (field.menu=="Mod" || field.menu=="FX Mod") {
            for (int i=0;i<20;++i) for (int c=0;c<4;++c) {
                if (matrixFields()[i][c]!=&field) continue;
                open(str(field.menu),i%16);
                secondSource=c==sourceB;
                row=c<2 ? 1 : c;
                return true;
            }
            return false;
        }
        open(str(field.menu));
        for (size_t i=0;i<pages.size();++i)
            for (size_t j=0;j<pages[i].rows.size();++j)
                if (pages[i].rows[j]==&field) {
                    page=int(i);
                    row=int(j)+1;
                    return true;
                }
        return false;
    }
    bool follow(int id) {
        if (id<0) return false;
        for (const auto& field:menuFields) if (field.parameter==id) return select(field);
        return false;
    }
    Screen render(const Session& session,Part part,const String& title) const {
        Screen result{};
        if (!active()) return result;
        if (patchPage()) return home(session,title,row);
        if (section=="Multi" && page==1) {
            const auto* m=session.activeMulti();
            const auto partName=m ? str(m->partNames[part==Part::b]) : str("—");
            result[0]=partName.substring(0,16).paddedRight(' ',17)+"2/4";
            result[1]=String(part==Part::b ? "Part B     " : "Part A     ")+str("—");
            result[2]=str("Bank       —");
            result[3]="Category   All";
        } else if (matrix()) {
            const bool fx=section=="FX Mod";
            const auto slot=session.routes(part)[page+(fx?16:0)];
            auto name=[](const std::string& s){return s.empty()?str("—"):str(s);};
            result[0]=String(row==1 && !secondSource?">sA  [":" sA  [")+(fx?"FxSlot ":"Slot ")+String(page+1)+
                      (row==1 && secondSource?"]  >sB":"]   sB");
            result[1]=name(slot.a).paddedRight(' ',10)+name(slot.b);
            result[2]=String(fx?"Fx Destin ":"Destin    ")+name(slot.destination);
            result[3]="Depth     "+(slot.depth ? signedText(*slot.depth):str("—"));
        } else {
            auto& p=pages[size_t(page)];
            auto number=String(page+1)+"/"+String(size());
            result[0]=p.title.substring(0,14).paddedRight(' ',20-number.length())+number;
            if (p.title=="POT CALIBRATE") result[1]="Set Pots to Centre";
            for (int i=0;i<int(p.rows.size());++i) {
                if (!p.rows[size_t(i)]) continue;
                auto& f=*p.rows[size_t(i)];
                auto value=fieldValue(session,part,f,title);
                if (const auto* s=session.menuState(part,f); s && s->pending) value="~"+value;
                auto label=str(f.field).substring(0,11);
                if (p.title=="USER WAVES") value="Summit";
                if (f.field=="NoiseLPF") label="Noise LPF";
                if (f.field=="NoiseHPF") label="Noise HPF";
                if (f.field=="Patch Level") label="PatchLevel";
                if (f.field=="FltShpMore") label="FltShpDual";
                if (f.group=="Chorus" && f.field=="Depth") label="ChorDepth";
                if (f.group=="Chorus" && f.field=="Feedback") label="ChorFback";
                if (f.field=="Modrate") label="ModRate";
                if (f.field=="Name" && value.length()>13) label.clear();
                result[i+1]=label.isEmpty() ? value : label.paddedRight(' ',jmax(18-value.length(),label.length()+1))+value;
            }
        }
        if (result[row].isNotEmpty()) result[row]=result[row].substring(0,19).paddedRight(' ',19)+">";
        return result;
    }
};
} // namespace summit::hardware
