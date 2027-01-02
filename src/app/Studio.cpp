#include "HardwarePanel.h"
#include "Devices.h"
#include "PatchNames.h"
#include "MenuBrowser.h"
#include "ModMap.h"
#include "Shapes.h"
#include "NoteMonitor.h"
#include <chrono>
#include <future>

namespace summit {
namespace {
TimeMs nowMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

void panel(Graphics& g, Rect r, const String& title, Colour accent) {
    g.setColour(surface);
    g.fillRoundedRectangle(r.toFloat(), 10);
    g.setColour(edge);
    g.drawRoundedRectangle(r.toFloat().reduced(.5f), 10, 1);
    auto heading = r.reduced(17, 6).removeFromTop(28);
    g.setColour(accent);
    g.fillRoundedRectangle(heading.getX(), heading.getY()+8, 3, 12, 1.5f);
    heading.removeFromLeft(11);
    label(g, heading, title, 13.5f, accent, true);
}

String preview(const Bytes& bytes, size_t count) {
    return String(hex(std::span<const Byte>(bytes).first(std::min(count, bytes.size()))))
        + (bytes.size() > count ? str(" …") : String{});
}

class Monitor final : public Component, private ListBoxModel {
    Session& session;
    ListBox list{"MIDI events", this};
    TextEditor details;
    TextButton pause{"Pause view"}, clear{"Clear"}, save{"Export log"};
    std::vector<Record> frozen;
    int count = 0;
    bool paused = false;
public:
    explicit Monitor(Session& s) : session(s) {
        for (auto* item : std::initializer_list<Component*>{&list,&details,&pause,&clear,&save}) addAndMakeVisible(item);
        list.setColour(ListBox::backgroundColourId, surface);
        list.setRowHeight(27);
        details.setReadOnly(true);
        details.setMultiLine(true);
        details.setFont(Font(FontOptions(Font::getDefaultMonospacedFontName(), 14.f, Font::plain)));
        details.setText("Select a row to inspect its raw MIDI bytes. Export the log for complete data.");
        clear.onClick = [this] {
            session.clearLog();
            frozen.clear();
            list.deselectAllRows();
            details.clear();
            update();
        };
        pause.onClick = [this] {
            paused = !paused;
            if (paused) frozen.assign(session.log.begin(), session.log.end());
            else frozen.clear();
            pause.setButtonText(paused ? "Resume" : "Pause view");
            list.deselectAllRows();
            update();
        };
        save.onClick = [this] { exportNow(); };
    }
    std::function<void()> exportNow;
    void update() {
        count = int(paused ? frozen.size() : session.log.size());
        list.updateContent();
        if (!paused && count > 0) list.scrollToEnsureRowIsOnscreen(count - 1);
        list.repaint();
        repaint();
    }
    void resized() override {
        auto r = getLocalBounds();
        auto bar = r.removeFromTop(40);
        save.setBounds(bar.removeFromRight(116).reduced(3, 3));
        clear.setBounds(bar.removeFromRight(80).reduced(3, 3));
        pause.setBounds(bar.removeFromRight(116).reduced(3, 3));
        r.removeFromTop(38);
        details.setBounds(r.removeFromBottom(104));
        r.removeFromBottom(10);
        list.setBounds(r);
    }
    void paint(Graphics& g) override {
        auto r = getLocalBounds();
        label(g, r.removeFromTop(40).withTrimmedRight(315), "MIDI events    /    " + String(count)
            + str(" visible    ·    ") + String(session.discarded) + " retired", 18, textColour, true);
        auto header = r.removeFromTop(38).reduced(10, 0);
        for (auto [width, name] : {std::pair{124, "TIME   /   MS"}, {96, "DIRECTION"}, {55, "CH"}, {222, "HEX"}})
            label(g, header.removeFromLeft(width), name, 12, soft, true);
        label(g, header, "DECODED", 12, soft, true);
    }
private:
    int getNumRows() override { return count; }
    const Record* row(int i) const {
        if (i < 0) return nullptr;
        if (paused) return i < int(frozen.size()) ? &frozen[i] : nullptr;
        return i < int(session.log.size()) ? &session.log[i] : nullptr;
    }
    void selectedRowsChanged(int i) override {
        if (auto* item = row(i))
            details.setText(String(item->description) + "\n" + preview(item->bytes, 2048), false);
    }
    void paintListBoxItem(int i, Graphics& g, int width, int height, bool selected) override {
        const auto* item = row(i);
        if (!item) return;
        g.fillAll(selected ? Colour(0xff344a50) : i%2 == 0 ? surface : Colour(0xff191c23));
        auto r = Rect(0,0,width,height).reduced(10,0);
        label(g, r.removeFromLeft(124), String(item->time), 14, soft);
        String direction(item->direction);
        label(g, r.removeFromLeft(96), direction, 13, direction.endsWith("IN") ? mint : orange, true);
        label(g, r.removeFromLeft(55), item->channel ? String(item->channel) : str("—"), 14, soft);
        label(g, r.removeFromLeft(222), preview(item->bytes, 8), 14, purple);
        label(g, r, String(item->description), 14);
    }
};

class Studio final : public Component, private Timer {
    Theme theme;
    TooltipWindow tooltip{this, 700};
    Devices devices;
    Session session;
    Monitor monitor{session};
    Part part = Part::single;
    MenuBrowser menus{session,part};
    ModMap modMap{session,part};
    NoteMonitor noteMonitor;
    ToggleButton monitorTone{"Computer note tone"};
    ToggleButton fullScalePads{"Animate press 127"};
    bool testingOnly=false;
    hardware::Panel instrument;
    std::array<TextButton,7> switchButtons;
    std::array<TextButton,10> pageButtons;
    TextButton valueDown{str("Value −")}, valueUp{"Value +"};
    int switchId=-1;
    ComboBox zoom;
    PatchNames names;
    ComboBox bank, programs;
    TextButton loadPatch{"Load"}, backPatch{"Patch -"}, patch{"Patch +"};
    TextButton randomPatch{"Random"}, undoRandom{"Undo"};
    ToggleButton autoRead{"Auto-read patches on USB"};
    bool preferReads=true, customReadPort=false;
    bool patchesLocked=false, loadConfirmed=false;
    enum class PatchAction { load, step, initialise };
    TextButton readPatch{"Read patch"}, fetchNames{"Refresh names"}, lockPatches{"Lock patches"};
    Label patchTitle;
    TextButton importFile{"Import .syx"}, linkFile{"Link to slot"}, exportSound{"Export received .syx"};
    unsigned labelContext = 0, knownBackups = 0;
    TimeMs readFeedbackUntil=0;
    TextButton previous{"<"}, next{">"};
    static constexpr int perPage = 12;
    static constexpr int pageCount = (int(controlIds.size())+perPage-1)/perPage;
    int largePage = 0;
    std::vector<int> largeOrder;
    TextButton isolate{"Panel only"};
    bool panelOnly = false;
    bool keyPressed(const KeyPress& key) override {
        if (key==KeyPress::escapeKey && page==0 && instrument.showingMenu()) {
            instrument.closeDisplay();
            sync();
            return true;
        }
        if (key == KeyPress::escapeKey && panelOnly) {
            isolate.onClick();
            return true;
        }
        return false;
    }
    bool detailed() const { return zoom.getSelectedId() == 99; }
    bool selectionVisible() const { return detailed() || !instrument.controlBounds(selected).isEmpty(); }
    bool showingShapes() const { return page==0 && !panelOnly && !detailed(); }
    int selectedTarget() const { return session.knobTarget(part,selected); }
    bool comparing=false;
    Shapes shapes;
    std::array<TextButton,6> tabs;
    std::array<std::unique_ptr<ParameterView>, controlIds.size()> controls;
    Rect body, toolbar;
    int page = 0, selected = editorIds[0], frameCounter = 0;
    TimeMs lastScan = 0, lastPaint = 0;
    String notice;
    TimeMs noticeUntil = 0;
    bool simulated = false, simulationOnline = true;
    TextButton baseline{"Set reference"}, restore{"Restore selected"}, move{"Move control"};
    ComboBox target;
    TextButton setA{"Set A"}, setB{"Set B"}, exportPair{"Export pair"}, sample{"Test frame"}, partial{"Partial frame"};
    TextEditor notes, differences;
    ComboBox mode, endpoint, inputs, outputs, global, chA, chB;
    Routing usbChannels{false,1,1,1};
    unsigned knownChannels=0;
    File channelFile;
    TextButton sendMode{"Send Single"}, copyStatus{"Copy status"}, readChannels{"Read channels"};
    ToggleButton fm{"Summit firmware 2.1 or later"}, arm{"Enable parameter output"};
    TextButton disconnect{"Disconnect"}, refresh{"Rescan"}, usbEdits{"Connect USB"};
    bool preferEdits=true;
    std::unique_ptr<FileChooser> chooser;
    std::future<String> result;
    std::array<std::vector<Component*>,6> groups;
public:
    explicit Studio(bool testing=false)
        : names(testing ? File{} : File::getSpecialLocation(File::userApplicationDataDirectory)
                                       .getChildFile("Summit Studio")) {
        testingOnly=testing;
        setLookAndFeel(&theme);
        setOpaque(true);
        for (int i=0; i<int(tabs.size()); ++i) {
            addAndMakeVisible(tabs[i]);
            tabs[i].setButtonText(StringArray{"Front Panel","MIDI Monitor","Capture","Settings","Menus","Mod Map"}[i]);
            tabs[i].onClick = [this,i] { show(i); };
        }
        groups[0] = {&instrument, &zoom, &isolate, &usbEdits, &patchTitle, &previous, &next,
                     &bank, &programs, &loadPatch, &backPatch, &randomPatch, &undoRandom,
                     &readPatch, &lockPatches, &importFile, &linkFile};
        addChildComponent(shapes);
        addChildComponent(exportSound);
        for (int i=0;i<int(pageButtons.size());++i) {
            auto& button=pageButtons[i];
            addChildComponent(button);
            button.setButtonText(String(i+1));
            button.setTitle("Menu page "+String(i+1));
            button.onClick=[this,i]{instrument.chooseSoundPage(i);};
        }
        for (auto* button:{&valueDown,&valueUp}) {
            addChildComponent(button);
            button->onClick=[this,button] {
                if (instrument.soundPageCount() && instrument.selectedField() && button->isEnabled())
                    instrument.onStep(button==&valueUp ? 1 : -1);
            };
        }
        for (int i=0;i<int(switchButtons.size());++i) {
            auto& button=switchButtons[i];
            addChildComponent(button);
            button.onClick=[this,i] {
                if (switchId>=0 && switchId==instrument.inspectedSwitch())
                    instrument.onEdit(switchId,registry[switchId].low+i);
            };
        }
        groups[4]={&menus};
        groups[5]={&modMap};
        modMap.onChoose=[this](int index) {
            instrument.openMenu(index<16?"Mod":"FX Mod",index%16);
            noticeUntil=0;
            if (!simulated) instrument.onEdit(findParameter(index<16 ? "mod_matrix_selection" : "fx_mod_matrix_selection"),index%16);
            sync();
        };
        modMap.showPanel=[this] {
            zoom.setSelectedId(1,sendNotificationSync);
            show(0);
        };
        modMap.switchPart=[this]{target.setSelectedId(part==Part::a?2:1,sendNotificationSync);};
        instrument.onScreenButton=[this](std::string_view name) {
            if (session.routing.sharedMulti()) {
                message("Multi needs separate channels. Set Global 1, A 2, B 3 on Summit Settings page 4, then match them in the app.");
                return;
            }
            if (!devices.inputOpen() || !devices.outputOpen() ||
                !session.selectScreen(part,name,nowMs(),[this](const CC& cc){return devices.send(cc);}))
                message("Local display. Enable parameter output and connect both Summit MIDI ports to switch screens.");
        };
        instrument.onMenu=[this](String title) {
            if (title.isNotEmpty()) {
                menus.open(title);
                if (auto* field=instrument.selectedField()) menus.select(*field);
            }
            noticeUntil=0;
            sync();
        };
        instrument.onKey=[this](int key,int velocity) {
            const auto send=[this](Note n){return devices.sendNote(n);};
            session.releaseKey(nowMs(),send);
            if (key>=0 && !session.playKey(part,key,velocity,nowMs(),send))
                message("To play keys, leave file preview and check the selected Summit input, output and channels.");
            updateTone();
            sync();
        };
        patchTitle.setEditable(true,true);
        patchTitle.setFont(font(17,true));
        patchTitle.setColour(Label::textColourId,mint);
        patchTitle.setColour(Label::backgroundColourId,surface);
        patchTitle.setTooltip("Click to edit a local label. Known USB slots retain labels by mode and bank. Clear to reset.");
        patchTitle.onEditorShow = [this] {
            if (auto* field=patchTitle.getCurrentTextEditor()) {
                field->setInputRestrictions(20);
                field->setText(currentName(),false);
                field->selectAll();
            }
        };
        patchTitle.onTextChange = [this] {
            if (session.contextId!=labelContext) return;
            auto label=patchTitle.getText().trim().substring(0,20);
            if (auto slot=session.displayedSlot(); !simulated && slot) {
                if (!names.label(session.routing.multi,*slot,label))
                    message("Could not save the local label to disk.");
                refreshPrograms();
            } else {
                session.patchName=label.toStdString();
                if (simulated) refreshPrograms();
                if (!simulated) message("Bank unavailable. This label lasts until the next patch change.");
            }
            sync();
        };
        instrument.onName=[this]{ if (patchTitle.isEnabled()) patchTitle.showEditor(); };
        for (auto& item:hardware::panelItems) if (item.id>=0) largeOrder.push_back(item.id);
        previous.onClick=[this]{largePage=(largePage+pageCount-1)%pageCount; resized(); sync();};
        next.onClick=[this]{largePage=(largePage+1)%pageCount; resized(); sync();};
        isolate.onClick=[this] {
            panelOnly=!panelOnly;
            isolate.setButtonText(panelOnly?"Show tools":"Panel only");
            if (panelOnly) zoom.setSelectedId(1,dontSendNotification);
            for (auto& t : tabs) t.setVisible(!panelOnly);
            for (auto* item : std::initializer_list<Component*>{&zoom,&baseline,&restore})
                item->setVisible(!panelOnly);
            noticeUntil=0;
            resized();
            sync();
        };
        for (int i=0;i<int(std::size(hardware::views));++i) zoom.addItem(hardware::views[i].name,i+1);
        zoom.addSeparator();
        zoom.addItem("Large controls",99);
        zoom.setSelectedId(1,dontSendNotification);
        zoom.onChange=[this] {
            releasePerformance();
            if (detailed()) largePage=int(std::find(largeOrder.begin(),largeOrder.end(),selected)-largeOrder.begin())/perPage;
            noticeUntil=0;
            resized();
            sync();
        };
        instrument.onEdit=[this](int id,int raw) {
            if (id<0) return;
            auto& param=registry[id];
            if (param.matrixSelector() && !session.armed) {
                if (!simulated) message("Local page. Enable parameter output and connect both Summit MIDI ports to select a slot.");
                return;
            }
            if (!session.canEdit(part,id)) {
                message(session.routing.sharedMulti() ? "Part edits need different Global, A and B channels on both devices." :
                    !session.firmware21 && param.firmware=="2.1" ?
                    "Confirm Summit firmware 2.1 or later in Settings before using this control." :
                    session.previewing() ? "File preview is read only." :
                    "Check USB edits, MIDI ports and channels in Settings. Set Summit CC/NRPN to Rec+Tran.");
                return;
            }
            const auto current=session.displayValue(part,param.id);
            if (raw<0) {
                if (param.id=="voice_keyboard_octave")
                    raw=jlimit(param.low,param.high,current.value_or(64)+(raw==-2?-1:1));
                else if (!current && param.low==0 && param.high==1) raw=1;
                else raw=current && *current<param.high ? *current+1 : param.low;
            }
            if (param.matrixSelector() && !simulated) {
                const bool sent=devices.inputOpen() && devices.outputOpen() &&
                    session.selectMatrixPage(part,id,raw,nowMs(),[this](const CC& cc){return devices.send(cc);});
                if (!sent) message("Local page. Check MIDI ports and wait for any transfer to finish.");
                else {
                    const auto targetName=part==Part::a ? "Part A" : "Part B";
                    message(str(param.label)+" "+String(param.display(raw))+" requested"+
                        (session.routing.multi ? String(". Select ")+targetName+" on the Summit to see it." : String(".")));
                }
            } else if (session.edit(part,id,raw,nowMs())) {
                if (page==0) instrument.showAdjustment(id,nowMs());
                if (param.id.starts_with("oscillator_") && param.id.ends_with("_wave") && raw==4)
                    instrument.openMenu("Osc",2+2*(param.id[11]-'1'));
                if (!simulated && !param.localOnly()) {
                    auto* field=instrument.selectedField();
                    auto value=field && field->parameter==id ? hardware::oledValue(session,part,*field) : valueText(param,raw);
                    message(str(param.label)+"   /   "+value+"   /   Unconfirmed MIDI edit");
                } else noticeUntil=0;
            }
            sync();
        };
        instrument.onGesture=[this](Gesture kind,int value) {
            if (!session.perform(part,kind,value,nowMs(),[this](Performance p){return devices.perform(p);}))
                message(session.routing.sharedMulti() ? "Use distinct channels on both devices for part wheels and Animate." :
                    "Performance control unavailable. Leave preview and check the selected Summit input and output.");
            else if (value && (kind==Gesture::animate1 || kind==Gesture::animate2)) {
                const auto lamps=session.indicators(part);
                const int index=kind==Gesture::animate2;
                if (lamps.assignmentsKnown && !lamps.assignments[index]) {
                    const auto other=part==Part::a?Part::b:Part::a;
                    if (session.routing.multi && session.indicators(other).assignments[index])
                        message(String("This pad is assigned on Part ")+(other==Part::a?"A":"B")+". Select that part to play it.");
                    else message("This pad has no active route on this part. Search for Animate in Mod Map.");
                } else if (session.keys()==Session::Keys{})
                    message("Play a note while pressing Animate. With the mouse, hold an on-screen key and press 1 or 2.");
                else noticeUntil=0;
            }
            updateTone();
            sync();
        };
        instrument.onStep=[this](int step) {
            if (const int id=instrument.adjustmentId(); id>=0) {
                const auto& p=registry[id];
                if (auto value=session.displayValue(part,p.id))
                    instrument.onEdit(id,jlimit(p.low,p.high,*value+step));
                return;
            }
            if (auto field=instrument.selectedField()) {
                if (instrument.patchSelection()) {
                    auto slot=session.displayedSlot().value_or(destination());
                    choosePatch(slot.offset(step,field->field=="Bank"));
                    return;
                }
                stepField(*field,step);
                return;
            }
            const int inspected=instrument.inspectedSwitch();
            const int id=inspected>=0 ? inspected : selectedTarget();
            const auto& p=registry[id];
            auto v=session.displayValue(part,p.id);
            instrument.onEdit(id,jlimit(p.low,p.high,v.value_or(p.low)+step));
        };
        menus.recall=[this](const String& section){return instrument.recalledField(section);};
        menus.onSelect=[this](const MenuField& field){
            noticeUntil=0;
            instrument.followField(field,true);
            sync();
        };
        menus.onStep=[this](const MenuField& field,int step){
            instrument.followField(field);
            stepField(field,step);
        };
        modMap.onEdit=instrument.onEdit;
        instrument.onInitialise=[this] {
            if (!simulated && !session.routing.multi) return confirmSingleInit();
            if (auto slot=initialSlot()) choosePatch(*slot,PatchAction::initialise);
            else message("Bank D has no known Init slot. Use Initialise on the Summit.");
        };
        instrument.onMode=[this](bool multi) {
            if (simulated) mode.setSelectedId(multi?2:1,sendNotificationSync);
            else chooseMode(multi);
        };
        instrument.onLayout=[this](int layout) {
            if (session.routing.sharedMulti()) {
                message("Shared MIDI channel. The Summit handles the keyboard layout.");
                return;
            }
            if (!session.routing.multi || !session.routing.valid() || session.previewing()) {
                message("Select Multi and match both part channels to route the app keyboard.");
                return;
            }
            instrument.releaseKey();
            session.keyboardLayout=session.keyboardLayout==layout ? -1 : layout;
            message(session.keyboardLayout==0 ? "App keys play A and B. Set the hardware layout on the Summit." :
                    session.keyboardLayout==1 ? "App keys split between A and B. Shift-click a key to set the first B note." :
                    session.keyboardLayout==2 ? "App keys play the selected part. Set the hardware layout on the Summit." :
                    "App keys use Global. The Summit applies its own Multi keyboard layout.");
            sync();
        };
        instrument.onSplit=[this](int note) {
            session.splitNote=note;
            message("App split set to MIDI note "+String(note)+". Lower keys play A. This key and higher play B.");
            sync();
        };
        instrument.onCompare=[this](bool down) {
            comparing=down;
            instrument.setCompare(down);
            if (down) message("Comparing the panel with your reference. Release Compare to return.");
            else noticeUntil=0;
            sync();
        };
        shapes.onEdit=[this](int id,int value) {
            if (id==findParameter("filter_frequency") || id==findParameter("filter_resonance")) selected=id;
            instrument.onEdit(id,value);
        };
        instrument.onLfo=[this] {
            const int id=findParameter("lfo_3_4_select");
            if (session.canEdit(part,id)) instrument.onEdit(id,session.showingLfo4(part)?0:1);
            else session.switchLfo(part);
            sync();
        };
        instrument.onZoom=[this](int z){zoom.setSelectedId(z+1,sendNotificationSync);};
        instrument.onInfo=[this](String info){message(info);};
        instrument.onPart=[this](Part p){target.setSelectedId(p==Part::a ? 1:2,sendNotificationSync);};
        for (size_t i=0; i<controls.size(); ++i) {
            int id = controlIds[i];
            auto& c = controls[i];
            c = std::make_unique<ParameterView>(id, registry[id].localOnly() ? purple : mint);
            c->drawCompact = [this](Graphics& g,const Component& view,int index,const State& state,bool focus) {
                instrument.drawEditor(g,view,index,session.knobTarget(part,index),state,focus);
            };
            c->select = [this,id] {
                if (registry[id].control==Control::toggle || registry[id].id=="local_master") instrument.closeDisplay();
                noticeUntil=0;
                selected=id;
                if (!simulated && registry[id].id=="local_master")
                    message("The Summit does not send Master Volume over MIDI. Voice page 3 controls Patch Level separately.");
                sync();
            };
            c->change = [this,id](int raw) {
                const auto destination=session.knobTarget(part,id);
                if (!simulated && registry[destination].id=="local_master")
                    message("Master Volume is hardware only. Use Voice page 3 for Patch Level.");
                else if (!session.canEdit(part,destination)) message("Output locked. Check the port, channel and firmware in Settings.");
                else if (session.edit(part,destination,raw,nowMs()))
                    instrument.showAdjustment(destination,nowMs());
                sync();
            };
            c->restore = [this,id] { selected = id; restoreOne(); };
            groups[0].push_back(c.get());
        }
        for (Component* c : std::initializer_list<Component*>{&baseline,&restore,&move,&patch,&target}) groups[0].push_back(c);
        groups[1] = {&monitor};
        groups[2] = {&setA,&setB,&exportPair,&sample,&partial,&notes,&differences};
        groups[3] = {&mode,&sendMode,&copyStatus,&readChannels,&endpoint,&inputs,&outputs,&global,&chA,&chB,&fm,&arm,&disconnect,&refresh,&autoRead,&fetchNames,&monitorTone,&fullScalePads};
        for (auto& group : groups)
            for (auto* c : group) addChildComponent(c);
        baseline.onClick = [this] {
            session.baseline(part);
            message("Reference updated for known values in this part. Pending edits were skipped.");
            sync();
        };
        restore.onClick = [this] { restoreOne(); };
        target.addItemList({"Part A","Part B"},1);
        target.setSelectedId(1, dontSendNotification);
        target.onChange = [this] {
            releasePerformance();
            if (session.routing.multi) part = target.getSelectedId() == 1 ? Part::a : Part::b;
            sync();
        };
        move.onClick = [this] {
            const auto& p = registry[selectedTarget()];
            const int live = session.get(part,selectedTarget()).value().value_or(p.low);
            session.simulateMove(part, selectedTarget(), p.low + (live - p.low + 17) % (p.high - p.low + 1), nowMs());
            sync();
        };
        preparePatches();
        monitor.exportNow = [this] { chooseExport(false); };
        prepareCapture();
        prepareSettings();
        configure();
        if (!testingOnly) {
            refreshDevices(true);
            names.fetch();
        }
        auto desktop = Desktop::getInstance().getDisplays().getPrimaryDisplay();
        const auto width = desktop ? jlimit(980,1560,desktop->userArea.getWidth()-64) : 1280;
        const int available=desktop ? desktop->userArea.getHeight()-66 : 900;
        setSize(width,jmax(660,jmin(available,roundToInt(width*.32f)+452)));
        show(0);
        startTimerHz(60);
    }
    ~Studio() override {
        stopTimer();
        releasePerformance();
        instrument.onKey={};
        noteMonitor.close();
        devices.close();
        setLookAndFeel(nullptr);
    }
    void releasePerformance() {
        instrument.releaseControls();
        instrument.cancelHold();
        session.releasePerformance(nowMs(),[this](Performance p){return devices.perform(p);});
    }
    void show(int index) {
        if (index!=page) releasePerformance();
        page = index;
        for (int i=0; i<int(tabs.size()); ++i) {
            tabs[i].setToggleState(i == page, dontSendNotification);
            for (auto* c : groups[i]) c->setVisible(i == page);
        }
        if (page == 1) monitor.update();
        if (page==4 && !menus.searching()) {
            if (auto* field=instrument.selectedField()) menus.select(*field);
        }
        resized();
        sync();
        if (page==5) modMap.followPanel(instrument.matrixSlot());
    }
    void paint(Graphics&) override;
    void mouseDown(const MouseEvent&) override;
    void resized() override;
    bool smoke(const File&);
private:
    bool testSoundPages();
    void message(const String& s) { notice = s; noticeUntil = nowMs()+5000; repaint(); }
    void restoreOne() {
        if (!session.restore(part,selectedTarget(),nowMs())) message("No restorable difference, or output is locked.");
        sync();
    }
    void updateTone() {
        if (testingOnly || (!simulated && !monitorTone.getToggleState())) return;
        auto error=noteMonitor.update(session.keys(),session.wheelPositions(part));
        if (error.isNotEmpty()) message("Computer audio unavailable. "+error);
    }
    void preparePatches();
    void chooseBackup();
    void exportReceived();
    void refreshPrograms();
    PatchSlot destination() const { return {bank.getSelectedId(),programs.getSelectedId()-1}; }
    void stepField(const MenuField&,int);
    std::optional<PatchSlot> initialSlot() const;
    void chooseMode(bool);
    void submitMode(bool,const Session::Send&);
    bool confirmPatch(PatchAction) const;
    void choosePatch(PatchSlot,PatchAction=PatchAction::load);
    void sendPatch(PatchSlot,PatchAction);
    String currentName() const;
    String patchPosition() const;
    String patchText() const;
    void prepareCapture();
    String channelSummary() const;
    String connectionReport() const;
    String slotSummary(const Session::SlotCheck&) const;
    void prepareSettings();
    void chooseExport(bool pair);
    void refreshDevices(bool force);
    void configure(bool readRouting=false);
    void rememberChannels();
    void confirmSingleInit();
    void sync();
    Rect displayInfo() const { return getLocalBounds().reduced(24,0).removeFromBottom(138).removeFromTop(86); }
    Rect displayRows() const { return displayInfo().withTrimmedTop(1).removeFromLeft(318).reduced(14,6); }
    void updateDisplayControls();
    void timerCallback() override;
};

void Studio::preparePatches() {
    importFile.setTooltip("Open a current Single, Single bank or current Multi file in the matching mode. No MIDI output.");
    importFile.onClick=[this]{chooseBackup();};
    exportSound.setTooltip("Export the exact last Summit reply. Click Read patch first to include later changes.");
    exportSound.onClick=[this]{exportReceived();};
    linkFile.setTooltip("Use this file for the selected bank and program until you disconnect. Sends nothing.");
    linkFile.onClick=[this] {
        const auto slot=destination();
        if (session.linkPreview(slot)) {
            message("Linked this preview to "+str(slot.code())+" for this session. Select that slot on Summit or click Load.");
            sync();
        }
    };
    bank.addItemList({"Bank A","Bank B","Bank C","Bank D"},1);
    bank.setSelectedId(1,dontSendNotification);
    bank.onChange=[this]{refreshPrograms();};
    programs.setTooltip("Choose a destination, then press Load. The title shows the current patch.");
    loadPatch.onClick=[this]{choosePatch(destination());};
    for (auto* step:{&backPatch,&patch})
        step->setTooltip("Switch immediately across banks A to D. Save edits on the Summit before stepping.");
    instrument.onPatch=[this](int direction) {
        choosePatch(session.displayedSlot().value_or(destination()).step(direction),PatchAction::step);
    };
    backPatch.onClick=[this]{instrument.onPatch(-1);};
    patch.onClick=[this]{instrument.onPatch(1);};
    randomPatch.setColour(TextButton::buttonColourId,mint.withAlpha(0.16f));
    randomPatch.setColour(TextButton::textColourOffId,mint);
    randomPatch.setTooltip("Vary the selected sound in temporary memory. Keep monitoring levels low. Saved patches stay intact.");
    undoRandom.setTooltip("Undo the last Random on this part. Later tweaks are kept. Requires known starting values.");
    randomPatch.onClick=[this] {
        if (!randomPatch.isEnabled() || (!simulated && patchesLocked)) return;
        const int count=session.randomize(part,std::uint32_t(juce::Random::getSystemRandom().nextInt()),nowMs());
        if (count) {
            const String targetName=part==Part::single ? "Single" : part==Part::a ? "Part A" : "Part B";
            message(targetName+"   /   "+String(count)+" random edits queued. "+
                (session.hasRandomUndo(part) ? "Undo restores the previous variation. Saved patches are unchanged."
                                             : "Starting values were missing. Read the patch before the next roll to enable Undo."));
        } else message("Wait for pending edits and check the selected part and MIDI output.");
        sync();
    };
    undoRandom.onClick=[this] {
        if (!undoRandom.isEnabled() || (!simulated && patchesLocked)) return;
        const int count=session.undoRandom(part,nowMs());
        message(count ? String(count)+" previous values queued. Later tweaks are unchanged." : "No unchanged random edits to undo.");
        sync();
    };
    lockPatches.onClick=[this] {
        patchesLocked=!patchesLocked;
        session.enablePatches(false);
        sync();
    };
    readPatch.setTooltip("Request the current patch from the selected MIDI ports. No edits or patch writes.");
    readPatch.onClick=[this] {
        if (session.requestCurrent(nowMs())) noticeUntil=0;
        sync();
    };
    fetchNames.setTooltip("Factory names load automatically. Click to check Novation for an updated list.");
    fetchNames.onClick=[this] {
        names.fetch();
        sync();
    };
}

void Studio::exportReceived() {
    const auto* frame=session.receivedPatch();
    if (!frame || session.readPending() || session.patchPending()) return;
    // Capture at the click. A program change while the chooser is open must
    // never substitute another sound or apply unconfirmed edits to this frame.
    const auto bytes=*frame;
    const auto type=session.routing.multi ? String("Multi") : String("Single");
    releasePerformance();
    chooser=std::make_unique<FileChooser>("Choose a folder for the last received "+type+" patch",
        File::getSpecialLocation(File::userDocumentsDirectory));
    chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories,
        [safe=Component::SafePointer<Studio>(this),bytes,type](const FileChooser& dialog) {
            const auto dir=dialog.getResult();
            if (!safe || !dir.isDirectory()) return;
            const auto file=dir.getNonexistentChildFile("Summit-"+type+"-"+
                Time::getCurrentTime().formatted("%Y%m%d-%H%M%S"),".syx",true);
            if (file.exists() || !file.appendData(bytes.data(),bytes.size()))
                safe->message("Could not export the received patch. Choose a writable folder.");
            else safe->message("Exported "+file.getFullPathName());
        });
}

void Studio::chooseBackup() {
    releasePerformance();
    chooser=std::make_unique<FileChooser>("Open a Summit patch or Single bank backup",File{},"*.syx;*.sysex");
    chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
        [safe=Component::SafePointer<Studio>(this),context=session.contextId](const FileChooser& dialog) {
            if (!safe || safe->session.contextId!=context) return;
            const auto file=dialog.getResult();
            if (file==File{}) return;
            MemoryBlock data;
            if (file.getSize()>int64(512*SinglePatch::size) || !file.loadFileAsData(data)) {
                safe->message("Cannot read this file. Choose up to four Single banks.");
                return;
            }
            auto& s=safe->session;
            auto bytes=std::span<const Byte>(static_cast<const Byte*>(data.getData()),data.getSize());
            if (s.routing.multi) {
                safe->message(s.importMulti(bytes) ?
                    "Multi file preview. Select A or B to inspect each part. Change patches to resume MIDI." :
                    "Check the MIDI channels and use one Mcurrent export.");
                safe->sync();
                return;
            }
            if (MultiPatch::parse(bytes)) {
                safe->message("This is a Multi patch. Choose Multi in Settings under Patch mode, then import the file again.");
                return;
            }
            const int count=s.importSingles(bytes);
            if (!count) safe->message("No changes. Expected a complete Summit Single .syx patch or bank in Single mode.");
            else if (s.previewing()) safe->message("File preview. Choose its destination and click Link to use it on future changes in this session.");
            else safe->message(String(count)+" Single backup(s) loaded for this session. "+(s.activeSingle() ?
                "Blue values come from the backup." : "Select a matching patch on Summit or with Load."));
            safe->sync();
        });
}

void Studio::refreshPrograms() {
    int selectedId=jmax(1,programs.getSelectedId());
    programs.clear(dontSendNotification);
    for (int i=0;i<128;++i) {
        auto entry=String(i).paddedLeft('0',3);
        const PatchSlot slot{bank.getSelectedId(),i};
        auto name=simulated ? str(Session::simulatedName(slot,session.routing.multi)) : names.lookup(session.routing.multi,slot);
        if (simulated && session.displayedSlot()==slot && !session.patchName.empty())
            name=str(session.patchName);
        if (session.initCheck()!=InitCheck::none && session.displayedSlot()==slot)
            name=currentName();
        else if (!simulated && !names.custom(session.routing.multi,slot)) {
            if (session.observedSlot==slot && session.hasCurrent()) name=currentName();
            else if (const auto* saved=session.savedSingle(slot)) name=str(saved->name);
        }
        if (name.isNotEmpty()) entry+="   "+name;
        programs.addItem(entry,i+1);
    }
    programs.setSelectedId(selectedId,dontSendNotification);
}

String Studio::currentName() const {
    if (simulated || !session.patchName.empty()) return str(session.patchName);
    if (session.initCheck()==InitCheck::sent && !session.hasCurrent()) return {};
    if (session.initCheck()==InitCheck::different && session.hasCurrent())
        return str(session.routing.multi ? session.activeMulti()->name : session.activeSingle()->name);
    const auto slot=session.displayedSlot();
    if (slot && names.custom(session.routing.multi,*slot)) return names.lookup(session.routing.multi,*slot);
    if (const auto* patch=session.activeMulti()) return str(patch->name);
    if (const auto* backup=session.activeSingle()) return str(backup->name);
    return slot ? names.lookup(session.routing.multi,*slot) : String{};
}

String Studio::patchPosition() const {
    if (auto slot=session.displayedSlot()) {
        auto code=str(slot->code());
        if (simulated) return "SIM "+code;
        auto source=names.custom(session.routing.multi,*slot) ? " Local" :
                      session.hasCurrent() ? " Summit" : session.activeSingle() ? " Backup" : " Factory";
        return (session.sentSlot ? "Sent " : "IN ")+code+source;
    }
    if (session.previewing()) return "File preview";
    if (session.hasCurrent() && !session.program) return session.routing.multi ? "Current Multi" : "Current Single";
    if (session.program) {
        const auto ch=session.programChannel;
        return String(ch==session.routing.global ? "Program " : ch==session.routing.a ? "Part A " : "Part B ")
            +String(*session.program).paddedLeft('0',3);
    }
    return "No program";
}

String Studio::patchText() const {
    auto name=currentName();
    if (name.isNotEmpty()) return name;
    if (auto slot=session.displayedSlot())
        return String(session.routing.multi ? "Multi " : "Single ")+str(slot->code());
    return session.program ? patchPosition() : String("Choose a patch");
}

void Studio::stepField(const MenuField& field,int delta) {
    const int id=field.parameter;
    if (id<0 || !registry[id].editable()) {
        message(str(field.field)+" has no verified editor. Adjust it on the Summit.");
        return;
    }
    const auto value=session.menuValue(part,field);
    if (!value) {
        message("Read the current patch or move the setting on the Summit first.");
        return;
    }
    const auto& p=registry[id];
    instrument.onEdit(id,jlimit(p.low,p.high,*value+delta));
}

std::optional<PatchSlot> Studio::initialSlot() const {
    if (simulated) return PatchSlot{4,0};
    if (!session.routing.multi) return {};
    const String init="Init Multi";
    // Prefer an explicit Multi label to a factory title.
    // Skip known replacements and slots that already failed the name check.
    for (bool known:{true,false}) for (int number=127;number>=0;--number) {
        const PatchSlot slot{4,number};
        if (!session.canInitialiseFrom(slot)) continue;
        const bool labelled=names.custom(true,slot);
        if (labelled && names.lookup(true,slot)!=init) continue;
        if (known && !labelled) continue;
        return slot;
    }
    return {};
}

void Studio::confirmSingleInit() {
    if (patchesLocked) return message("Patch changes are locked. Click Unlock in the patch browser.");
    if (session.previewing()) return message("Leave file preview before initialising the Summit.");
    if (!devices.inputOpen() || !devices.outputOpen() || session.patchPending() || !session.routing.valid())
        return message("Check both Summit ports and wait for any patch change to finish.");
    AlertWindow::showOkCancelBox(MessageBoxIconType::WarningIcon,"Initialise the temporary Single patch?",
        "Output "+outputs.getText()+"\n\nMake sure the Summit is in Single mode. "
        "This replaces unsaved edits with Novation's Init Patch in temporary memory. All saved patches stay intact.",
        "Initialise","Cancel",this,ModalCallbackFunction::create(
        [safe=Component::SafePointer<Studio>(this),context=session.contextId](int ok) {
            if (!ok || !safe || safe->session.contextId!=context || safe->simulated ||
                safe->session.routing.multi || safe->patchesLocked || safe->session.patchPending() ||
                !safe->devices.inputOpen() || !safe->devices.outputOpen()) return;
            safe->releasePerformance();
            const bool enabled=safe->session.patchOutput();
            safe->session.enablePatches(true);
            const bool sent=safe->session.initialiseSingle(nowMs(),[safe]{return safe->devices.initialiseSingle();});
            safe->session.enablePatches(enabled);
            if (!sent) safe->message("Single Init was not sent. Wait for MIDI to settle and try again.");
            else safe->noticeUntil=0;
            safe->sync();
        }));
}

void Studio::chooseMode(bool multi) {
    if (simulated) return;
    if (!session.armed || !devices.inputOpen() || !devices.outputOpen()) {
        message("Switching mode requires parameter output and both Summit MIDI ports.");
        return;
    }
    submitMode(multi,[this](const CC& cc){return devices.send(cc);});
}

void Studio::submitMode(bool multi,const Session::Send& send) {
    const auto route=session.routing;
    // A press inside the current mode's menu returns to its patch display.
    // At home an explicit press retries the transition even if our mode is stale.
    const bool home=page==0 && route.multi==multi && instrument.showingMenu() && !route.sharedMulti();
    const auto source=multi ? Part::single : (part==Part::b ? Part::b : Part::a);
    if (!home && !multi && route.shared()) {
        message("Press Single on the Summit. For one-click switching, set Global 1, A 2, B 3 on Summit Settings 4/33, then click Read channels.");
        return;
    }
    if (!home && !route.modeChannel(source,multi)) {
        message("Check MIDI channels. Set Global 1, A 2, B 3 on Summit Settings 4/33 and click Read channels.");
        return;
    }
    if (!home) releasePerformance();
    const bool sent=home ? session.selectScreen(part,multi?"Multi":"Single",nowMs(),send)
                         : session.switchMode(source,multi,nowMs(),send);
    if (sent) {
        instrument.closeDisplay();
        noticeUntil=0;
    } else message("Mode request failed. Wait for MIDI transfers to finish and check both ports.");
    sync();
}

bool Studio::confirmPatch(PatchAction action) const {
    if (simulated || action==PatchAction::step) return false;
    if (action==PatchAction::initialise) return true;
    if (!loadConfirmed || !session.patchOutput() || !session.displayedSlot()) return true;
    for (auto p : {Part::single,Part::a,Part::b})
        for (int id=0;id<int(registry.size());++id) {
            if (!registry[id].editable() || registry[id].matrixSelector()) continue;
            const auto& state=session.get(p,id);
            if (state.modified() || state.pending || state.local || state.lastEdit>=0) return true;
        }
    return false;
}

void Studio::choosePatch(PatchSlot slot,PatchAction action) {
    if (session.patchPending() || !slot.valid()) return;
    if (!simulated && patchesLocked) {
        message("Patch changes are locked. Click Unlock in the patch browser.");
        return;
    }
    if (!session.connected || (!simulated && (!devices.inputOpen() || !devices.outputOpen()))) {
        message("Choose the Summit MIDI input and output in Settings.");
        return;
    }
    if (!session.routing.valid()) { message("Check the MIDI channels in Settings."); return; }
    if (!confirmPatch(action)) return sendPatch(slot,action);
    const bool initialise=action==PatchAction::initialise;
    const auto title=String("Load ")+(initialise ? (session.routing.multi ? "Init Multi from " : "Init Patch from ") :
                                            (session.routing.multi ? "Multi " : "Single "))+str(slot.code())+"?";
    String detail="Match the mode on Summit and set Bank/Patch to Rec+Tran. Switching patches can discard unsaved edits.";
    if (initialise) {
        detail="Set Bank/Patch to Rec+Tran. This loads a factory Init slot. If you replaced it, your saved sound will load instead. ";
        detail+=session.routing.multi ? "Both parts will change. " : "";
        detail+="Unsaved edits will be lost. Nothing is saved to the Summit.";
    }
    AlertWindow::showOkCancelBox(MessageBoxIconType::WarningIcon,title,
        "Output "+outputs.getText()+"   /   Global channel "+String(session.routing.global)
        +"\n\n"+detail+
         "\n\nLoad enables further patch changes until you lock patches or change the connection or routing.",
        "Load", "Cancel", this, ModalCallbackFunction::create(
            [safe=Component::SafePointer<Studio>(this),context=session.contextId,slot,action](int ok){
                if (ok && safe && safe->session.contextId==context && !safe->simulated
                    && !safe->patchesLocked && safe->devices.inputOpen() && safe->devices.outputOpen()) {
                    safe->loadConfirmed=true;
                    safe->sendPatch(slot,action);
                }
            }));
}

void Studio::sendPatch(PatchSlot slot,PatchAction action) {
    releasePerformance();
    const bool enabled=session.patchOutput();
    if (!simulated) session.enablePatches(true);
    const bool queued=action==PatchAction::initialise ? session.requestInitialise(slot,nowMs()) : session.requestPatch(slot,nowMs());
    if (!queued) {
        session.enablePatches(enabled);
        message("Patch was not queued. Wait for MIDI to settle and try again.");
    } else noticeUntil=0;
    sync();
}

void Studio::prepareCapture() {
    differences.setMultiLine(true);
    differences.setReadOnly(true);
    differences.setFont(Font(FontOptions(Font::getDefaultMonospacedFontName(), 15.f, Font::plain)));
    notes.setTextToShowWhenEmpty("Firmware, mode, bank, patch, part, control and displayed values before / after", soft);
    setA.onClick = [this] {
        if (session.capture.setA()) differences.setText("A is pinned. Change one parameter, send the dump again and choose Set B.");
        else message("A fresh complete frame is required.");
        sync();
    };
    setB.onClick = [this] {
        if (session.capture.setB()) differences.setText(String(session.capture.diff(150)), false);
        else message("Set A first, then receive a fresh complete frame.");
        sync();
    };
    sample.onClick = [this] {
        if (simulated && simulationOnline) {
            // Educational/non-commercial ID. This local test frame never reaches a MIDI port.
            session.receive(Bytes{0xf0, 0x7d, 0x01, Byte(++frameCounter%128), 0xf7}, nowMs());
            message("Synthetic frame generated locally. No Summit format is implied.");
            sync();
        }
    };
    partial.onClick = [this] {
        if (simulated && simulationOnline) {
            session.partial(3,nowMs());
            message("Incomplete frame simulated. See the timeout in MIDI Monitor after two seconds.");
        }
    };
    exportPair.onClick = [this] { chooseExport(true); };
}

void Studio::chooseExport(bool pair) {
    if (result.valid()) { message("An export is in progress."); return; }
    chooser = std::make_unique<FileChooser>("Choose the parent folder for the new export",
        File::getSpecialLocation(File::userDocumentsDirectory));
    chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories,
                         [safe=Component::SafePointer<Studio>(this),pair](const FileChooser& fc) {
        const auto dir = fc.getResult();
        if (!safe || !dir.isDirectory()) return;
        auto& ui = *safe.getComponent();
        const auto tag = "Summit-" + Time::getCurrentTime().formatted("%Y%m%d-%H%M%S");
        auto file = dir.getNonexistentChildFile(tag, pair ? "" : ".tsv", true);
        auto meta = String("Summit Studio " SUMMIT_VERSION "\n") + (ui.simulated ? "SIMULATION ONLY" : "MIDI input / opaque SysEx")
            + "\nCaptured via " + ui.inputs.getText() + "\n" + ui.mode.getText() + " / Global "
            + ui.global.getText() + " / A " + ui.chA.getText() + " / B " + ui.chB.getText()
            + "\nExport " + Time::getCurrentTime().toISO8601(true) + "\n" + ui.notes.getText() + "\n";
        ui.result = std::async(std::launch::async, [file, pair, meta, snapshot=ui.session]() -> String {
            if (pair) {
               #if JUCE_WINDOWS
                const std::filesystem::path path(file.getFullPathName().toWideCharPointer());
               #else
                const std::filesystem::path path(file.getFullPathName().toStdString());
               #endif
                auto error = snapshot.capture.exportPair(path, meta.toStdString());
                if (!error.empty()) return String(error);
            } else {
                auto out = snapshot.exportLog();
                if (file.exists() || !file.appendData(out.data(), out.size())) return "Could not export the MIDI log.";
            }
            return "Saved " + file.getFullPathName();
        });
    });
}

String Studio::channelSummary() const {
    const auto& r=session.routing;
    const auto status=session.channelStatus();
    if (status==ChannelRead::waiting || status==ChannelRead::queued) return "Reading channels from the Summit...";
    const String source=simulated ? "Simulator" : status==ChannelRead::received ? "Summit reported" :
                        status==ChannelRead::failed ? "No reply / app only" : "App only / unverified";
    // Use the instrument's row order on Settings 4/33.
    return source+"    A "+String(r.a)+"    B "+String(r.b)+"    Global "+String(r.global);
}

String Studio::slotSummary(const Session::SlotCheck& check) const {
    const String target=check.part==Part::a ? "Part A" : check.part==Part::b ? "Part B" : "Single";
    auto s=target+" / "+str(registry[check.id].label)+" "+String(check.requested+1);
    if (!check.observed) return s+" requested / unconfirmed";
    if (*check.observed==check.requested) return s+" matched the returned value";
    return s+" requested / Summit returned slot "+String(*check.observed+1);
}

String Studio::connectionReport() const {
    String result="Summit Studio " SUMMIT_VERSION " / "+SystemStats::getOperatingSystemName()+"\n";
    result+="MIDI input "+String(devices.inputOpen()?"open":"closed")+" / output "+
        String(devices.outputOpen()?"open":"closed")+" / Summit pair "+String(devices.summitPair()?"yes":"no")+"\n";
    result+=channelSummary()+"\n";
    result+="App mode "+String(session.routing.multi ? (part==Part::a?"Multi A":"Multi B"):"Single")+
        " / parameter output "+String(session.armed?"on":"off")+" / auto-read "+String(session.autoReading()?"on":"off")+"\n";
    if (!session.routing.distinct()) result+="Overlapping channels / Multi to Single unavailable\n";
    result+=String("Current patch / ")+(session.previewing()?"file preview":session.readStatus()==PatchRead::timedOut?"no reply":
        session.readStatus()==PatchRead::wrongMode?"wrong buffer":session.readStatus()==PatchRead::failed?"read failed":
        session.readPending()?"reading":session.hasCurrent()?"received":"no current reply")+"\n";
    if (auto check=session.lastSlotCheck()) result+=slotSummary(*check)+"\n";
    return result+str(session.selectorHistory());
}

void Studio::prepareSettings() {
    endpoint.addItemList({"Offline simulator", "USB MIDI"},1);
    mode.addItemList({"Single","Multi"},1);
    endpoint.setSelectedId(2, dontSendNotification);
    mode.setSelectedId(1, dontSendNotification);
    channelFile=testingOnly ? File{} : File::getSpecialLocation(File::userApplicationDataDirectory)
        .getChildFile("Summit Studio").getChildFile("usb-channels.txt");
    if (channelFile.existsAsFile() && channelFile.getSize()<=32) {
        auto values=StringArray::fromTokens(channelFile.loadFileAsString().trim()," ","");
        if (values.size()==3 && values[0].containsOnly("0123456789") &&
            values[1].containsOnly("0123456789") && values[2].containsOnly("0123456789")) {
            Routing saved{true,values[0].getIntValue(),values[1].getIntValue(),values[2].getIntValue()};
            if (saved.valid()) usbChannels=saved;
        }
    }
    for (auto* box : {&global,&chA,&chB}) {
        for (int i=1;i<=16;++i) box->addItem(String(i),i);
        box->setSelectedId(box==&global ? usbChannels.global : box==&chA ? usbChannels.a : usbChannels.b, dontSendNotification);
        box->onChange = [this] {
            configure();
            rememberChannels();
        };
    }
    readChannels.setTooltip("Read Global, Part A and Part B channels from Summit. This never changes the instrument settings.");
    readChannels.onClick=[this] {
        if (devices.inputOpen() && devices.outputOpen() && session.requestChannels()) sync();
    };
    copyStatus.setTooltip("Copy version, MIDI connection, channels and recent panel requests. No names, notes or patch data.");
    copyStatus.onClick=[this] {
        SystemClipboard::copyTextToClipboard(connectionReport());
        message("Connection status copied. Patch names, notes and SysEx data are excluded.");
    };
    mode.setTooltip("Switch immediately with parameter output on. Set separate part channels and save edits first.");
    mode.onChange = [this] {
        const bool multi=mode.getSelectedId()==2;
        if (!simulated && session.armed && devices.inputOpen() && devices.outputOpen() && multi!=session.routing.multi) {
            // Keep the source route until the request has been sent.
            mode.setSelectedId(session.routing.multi ? 2 : 1,dontSendNotification);
            chooseMode(multi);
            return;
        }
        configure();
        if (!simulated && session.connected)
            message("Only the app mode changed. Enable parameter output to switch the Summit.");
    };
    sendMode.onClick=[this]{chooseMode(session.routing.multi);};
    fullScalePads.setToggleState(session.fullScalePads,dontSendNotification);
    fullScalePads.setTooltip("Send 127 when pressing Animate. Clear to use the chart's Hold value of 1. Release always sends 0.");
    fullScalePads.onClick=[this] {
        releasePerformance();
        session.fullScalePads=fullScalePads.getToggleState();
        sync();
    };
    sendMode.setTooltip("Request this mode on the Summit. Requires firmware 2.2 or later and parameter output.");
    monitorTone.setTooltip("Optional local sine tone for incoming and clicked notes. Use the Summit outputs for its actual sound.");
    monitorTone.onClick=[this] {
        if (!monitorTone.getToggleState()) noteMonitor.close();
        else updateTone();
    };
    autoRead.setTooltip("On Summit USB, read channels on connection and the patch on connection, program changes and idle checks.");
    autoRead.onClick=[this] {
        preferReads=autoRead.getToggleState();
        customReadPort=preferReads && !simulated && devices.inputOpen() && devices.outputOpen();
        session.enableAutoRead(preferReads && customReadPort,nowMs());
        if (session.autoReading() && devices.summitPair()) session.requestChannels();
        sync();
    };
    fm.onClick = [this] {
        const bool editing=session.armed;
        session.enable(false); // Discard any queued firmware-dependent edits from the old firmware setting.
        session.firmware21 = fm.getToggleState();
        session.enable(editing);
        sync();
    };
    endpoint.onChange = [this] {
        releasePerformance();
        simulated = endpoint.getSelectedId() == 1;
        const auto channels=simulated ? Routing{} : usbChannels;
        global.setSelectedId(channels.global,dontSendNotification);
        chA.setSelectedId(channels.a,dontSendNotification);
        chB.setSelectedId(channels.b,dontSendNotification);
        fm.setToggleState(false, dontSendNotification);
        if (simulated) { devices.close(); configure(); }
        else refreshDevices(true);
    };
    auto selectPort = [this] {
        if (simulated) return;
        const auto id = [](const auto& array, int i) -> String {
            return i >= 0 && i < array.size() ? array[i].identifier : String{};
        };
        releasePerformance();
        customReadPort=false;
        devices.select(id(devices.inputs,inputs.getSelectedId()-2), id(devices.outputs,outputs.getSelectedId()-2));
        fm.setToggleState(false, dontSendNotification);
        configure(true);
    };
    inputs.onChange = selectPort;
    outputs.onChange = selectPort;
    refresh.onClick = [this] { refreshDevices(true); };
    arm.setTooltip("Enable MIDI edits for this connection. In the simulator this sets the default for named Summit USB ports.");
    arm.onClick = [this] {
        preferEdits=arm.getToggleState();
        if (!simulated) session.enable(preferEdits && devices.inputOpen() && devices.outputOpen());
        sync();
    };
    usbEdits.onClick=[this] {
        if (simulated) {
            endpoint.setSelectedId(2,sendNotificationSync);
            if (session.armed) {
                message("USB edits on. Match channels and set CC/NRPN to Rec+Tran on your Summit.");
                return;
            }
        } else if (arm.isEnabled() && devices.summitPair() && devices.inputOpen() && devices.outputOpen()) {
            arm.setToggleState(!session.armed,dontSendNotification);
            arm.onClick();
            return;
        }
        if (panelOnly) isolate.onClick();
        show(3);
    };
    disconnect.onClick = [this] { simulationOnline = !simulationOnline; configure(); };
}

void Studio::refreshDevices(bool force) {
    lastScan = nowMs();
    if (simulated) return;
    const bool changed = devices.scan();
    if (!changed && !force) return;
    if (changed) {
        customReadPort=false;
        fm.setToggleState(false, dontSendNotification);
    }
    auto load = [](ComboBox& box, const auto& endpoints, String id) {
        box.clear(dontSendNotification);
        box.addItem(id.isEmpty() ? "None" : "None / unavailable",1);
        int selectedId = 1;
        for (int i=0; i<endpoints.size(); ++i) {
            box.addItem(endpoints[i].name + "   [" + endpoints[i].identifier + "]",i+2);
            if (endpoints[i].identifier == id) selectedId = i+2;
        }
        box.setSelectedId(selectedId, dontSendNotification);
    };
    load(inputs, devices.inputs, devices.inputId);
    load(outputs, devices.outputs, devices.outputId);
    if (changed || session.simulated) configure(true);
}

void Studio::configure(bool readRouting) {
    instrument.resetPages();
    releasePerformance();
    noteMonitor.close();
    if (!simulated) devices.discardQueued();
    Routing routing{mode.getSelectedId()==2, global.getSelectedId(), chA.getSelectedId(), chB.getSelectedId()};
    part = !routing.multi ? Part::single : target.getSelectedId() == 1 ? Part::a : Part::b;
    session.configure(routing, simulated, simulated ? simulationOnline : devices.inputOpen(),
                      fm.getToggleState(), nowMs());
    if (!simulated && preferEdits && devices.summitPair() && devices.inputOpen() && devices.outputOpen())
        session.enable(true);
    const bool permitted=preferReads && (simulated || devices.summitPair() || customReadPort);
    autoRead.setToggleState(simulated || !devices.inputOpen() || !devices.outputOpen() ? preferReads : permitted,
                            dontSendNotification);
    session.enableAutoRead(permitted && devices.outputOpen(),nowMs());
    if (readRouting && session.autoReading() && devices.summitPair()) session.requestChannels();
    differences.setText("Waiting for complete frames. Only the latest incoming frame can be pinned.", false);
    notes.clear();
    sync();
}

void Studio::mouseDown(const MouseEvent& event) {
    if (page!=0 || panelOnly || detailed() || !event.mods.isLeftButtonDown()) return;
    const auto rows=displayRows();
    if (rows.contains(event.getPosition())) instrument.chooseSoundRow((event.y-rows.getY())/18);
}

void Studio::updateDisplayControls() {
    const bool inspect=page==0 && !panelOnly && !detailed();
    const int count=inspect ? instrument.soundPageCount() : 0;
    auto bar=displayInfo().withTrimmedLeft(338+50).withTrimmedTop(7).removeFromTop(33);
    const int pageWidth=jmin(46,(bar.getWidth()-180)/int(pageButtons.size()));
    for (int i=0;i<int(pageButtons.size());++i) {
        auto& button=pageButtons[i];
        button.setVisible(i<count);
        if (i>=count) continue;
        button.setBounds(bar.removeFromLeft(pageWidth).withTrimmedRight(4));
        button.setToggleState(i==instrument.soundPage(),dontSendNotification);
    }
    valueDown.setVisible(count>0);
    valueUp.setVisible(count>0);
    if (count) {
        bar.removeFromLeft(14);
        valueDown.setBounds(bar.removeFromLeft(80));
        bar.removeFromLeft(5);
        valueUp.setBounds(bar.removeFromLeft(80));
        const auto* field=instrument.selectedField();
        const int id=field ? field->parameter : -1;
        const auto value=field ? session.menuValue(part,*field) : std::nullopt;
        const bool editable=value && session.canEdit(part,id);
        valueDown.setEnabled(editable && *value>registry[id].low);
        valueUp.setEnabled(editable && *value<registry[id].high);
    }
    exportSound.setVisible(inspect && instrument.saving());
    exportSound.setBounds(362,getHeight()-96,184,34);
    exportSound.setEnabled(session.hasCurrent() && !session.readPending() && !session.patchPending());
    const int id=inspect ? instrument.inspectedSwitch() : -1;
    if (id<0 && switchId<0) return;
    if (id!=switchId) {
        switchId=id;
        const auto labels=instrument.switchLabels();
        for (size_t i=0;i<switchButtons.size();++i) {
            auto& button=switchButtons[i];
            button.setVisible(id>=0 && labels[i].isNotEmpty());
            button.setButtonText(labels[i]);
        }
    }
    if (id<0) return;
    const auto& param=registry[id];
    const auto value=session.displayValue(part,param.id);
    const auto width=jmin(112,(getWidth()-390-(simulated?118:0))/(param.high-param.low+1));
    for (int i=0;i<=param.high-param.low;++i) {
        auto& b=switchButtons[i];
        b.setBounds(362+width*i,getHeight()-96,width-5,34);
        b.setEnabled(session.canEdit(part,id));
        b.setToggleState(value==param.low+i,dontSendNotification);
    }
}

void Studio::rememberChannels() {
    if (simulated) return;
    auto channels=session.routing;
    channels.multi=true;
    if (!channels.valid() || (channels.global==usbChannels.global &&
        channels.a==usbChannels.a && channels.b==usbChannels.b)) return;
    usbChannels=channels;
    if (channelFile!=File{} && (channelFile.getParentDirectory().createDirectory().failed() ||
        !channelFile.replaceWithText(String(channels.global)+" "+String(channels.a)+" "+String(channels.b))))
        message("USB channels changed for this session. Could not save the channel settings.");
}

void Studio::sync() {
    if (knownChannels!=session.channelRevision) {
        knownChannels=session.channelRevision;
        global.setSelectedId(session.routing.global,dontSendNotification);
        chA.setSelectedId(session.routing.a,dontSendNotification);
        chB.setSelectedId(session.routing.b,dontSendNotification);
        rememberChannels();
    }
    const bool online = session.connected;
    const bool valid = session.routing.valid();
    if (knownBackups!=session.backupRevision || labelContext!=session.contextId) {
        const int selectedPart=target.getSelectedId();
        const auto* multi=session.activeMulti();
        const bool identical=multi && multi->partNames[0]==multi->partNames[1];
        for (int i=0;i<2;++i) {
            String name=i==0 ? "Part A" : "Part B";
            if (identical) name+="   Ch "+String(i==0 ? session.routing.a : session.routing.b);
            else if (multi) name+="   "+str(multi->partNames[i]);
            target.changeItemText(i+1,name);
        }
        target.setSelectedId(selectedPart,dontSendNotification);
        target.setTooltip(identical ? "Both parts are named "+str(multi->partNames[0])+". Select A or B to see its settings." :
                                      target.getItemText(0)+"   /   "+target.getItemText(1));
    }
    if (knownBackups!=session.backupRevision) {
        knownBackups=session.backupRevision;
        if (labelContext==session.contextId) refreshPrograms();
    }
    if (labelContext!=session.contextId) {
        if (!simulated && mode.getSelectedId()!=(session.routing.multi?2:1)) {
            mode.setSelectedId(session.routing.multi?2:1,dontSendNotification);
            part=session.routing.multi ? (target.getSelectedId()==2?Part::b:Part::a) : Part::single;
        }
        patchTitle.hideEditor(true);
        labelContext=session.contextId;
        const auto slot=session.displayedSlot();
        const auto candidate=session.previewing() ? std::optional<PatchSlot>(destination()) : slot;
        bank.setSelectedId(candidate ? candidate->bank : 1,dontSendNotification);
        refreshPrograms();
        const auto number=candidate ? candidate->number : session.programChannel==session.routing.global ? session.program.value_or(0) : 0;
        programs.setSelectedId(number+1,dontSendNotification);
    }
    if (!session.patchOutput()) loadConfirmed=false;
    const bool browser=page==0 && !panelOnly;
    tabs[0].setToggleState(page==0,dontSendNotification);
    shapes.setVisible(showingShapes());
    if (showingShapes()) shapes.update(session,part);
    for (auto* c : std::initializer_list<Component*>{&bank,&programs,&loadPatch,&backPatch,&patch}) {
        c->setVisible(browser);
        c->setEnabled(!session.patchPending());
    }
    importFile.setVisible(browser && !simulated);
    importFile.setEnabled(!session.patchPending());
    lockPatches.setVisible(browser && !simulated && (online || patchesLocked));
    lockPatches.setButtonText(patchesLocked ? "Unlock" : "Lock patches");
    lockPatches.setEnabled(!session.patchPending());
    if (!simulated && patchesLocked)
        for (auto* button:{&loadPatch,&backPatch,&patch}) button->setEnabled(false);
    const bool canRoll=(simulated || (!patchesLocked && devices.inputOpen() && devices.outputOpen())) &&
                       session.canRandomize(part);
    randomPatch.setVisible(browser);
    undoRandom.setVisible(browser);
    randomPatch.setEnabled(canRoll);
    undoRandom.setEnabled(canRoll && session.hasRandomUndo(part));
    readPatch.setVisible(browser && !simulated && !session.previewing());
    readPatch.setEnabled(online && devices.outputOpen() && valid && !session.patchPending() && !session.readPending());
    const bool retry=session.readStatus()==PatchRead::timedOut || session.readStatus()==PatchRead::failed ||
                     session.readStatus()==PatchRead::wrongMode;
    readPatch.setButtonText(session.readPending() && !session.backgroundRead() ? "Reading..." : retry ? "Retry read" : "Read patch");
    fetchNames.setVisible(page==3 && !simulated);
    autoRead.setEnabled(!session.patchPending());
    linkFile.setVisible(browser && session.previewing() && !session.routing.multi);
    if (session.previewing()) linkFile.setButtonText("Link "+str(destination().code()));
    fetchNames.setEnabled(!names.loading());
    fetchNames.setButtonText(names.loading() ? "Refreshing..." : "Refresh names");
    patchTitle.setEnabled(online && valid && !session.patchPending() && !session.previewing());
    patchTitle.setColour(Label::textColourId,simulated ? mint : purple);
    if (!patchTitle.isBeingEdited())
        patchTitle.setText(patchText(),dontSendNotification);
    previous.setVisible(page==0 && detailed());
    next.setVisible(page==0 && detailed());
    target.setVisible(page==0 && !panelOnly && session.routing.multi);
    move.setVisible(page==0 && !panelOnly && simulated);
    move.setEnabled(online && valid && selectionVisible());
    baseline.setEnabled(online && valid);
    const auto& s = session.get(part,selectedTarget());
    restore.setEnabled(selectionVisible() && session.canEdit(part,selectedTarget()) && s.reference && (s.modified() || s.pending));
    instrument.setDisplay(session,part,patchText(),nowMs());
    // Apply a received selection once, after any route change has reset
    // the old display. Never synthesize an outbound button press.
    if (auto name=session.takeScreen(); !name.empty()) {
        if (name=="Single" || name=="Multi") instrument.closeDisplay();
        else if (name=="Settings" && session.channelRow()) instrument.openMenu("Settings",3,session.channelRow());
        else instrument.openSection(name);
        instrument.setDisplay(session,part,patchText(),nowMs());
        menus.open(str(name));
        if (auto* field=instrument.selectedField()) menus.select(*field);
        noticeUntil=0;
    }
    if (page == 0) {
        for (auto& c : controls) {
            const auto id=session.knobTarget(part,c->id);
            auto state=session.get(part,id);
            if (comparing && state.reference) {
                state.local=state.reference;
                state.pending.reset();
            }
            c->update(id,state,!comparing && session.canEdit(part,id),selected==c->id);
        }
    }
    updateDisplayControls();
    if (page==5) modMap.update(patchText());
    if (page==4) menus.update(patchText(),simulated ? "Sim" : session.hasCurrent() ? "Summit" : session.previewing() || session.activeSingle() ? "Backup" :
        session.sentSlot ? "Sent" : session.observedSlot ? "IN" : "Local");
    sample.setVisible(page==2 && simulated);
    partial.setVisible(page==2 && simulated);
    sample.setEnabled(online);
    partial.setEnabled(online);
    exportPair.setEnabled(!session.capture.b().empty());
    sendMode.setVisible(page==3 && !simulated);
    copyStatus.setVisible(page==3 && !simulated);
    const auto channelState=session.channelStatus();
    const bool reading=channelState==ChannelRead::queued || channelState==ChannelRead::waiting;
    const bool needsChannels=browser && !detailed() && online && !session.previewing() &&
        (!session.routing.distinct() || reading || channelState==ChannelRead::failed);
    readChannels.setVisible(!simulated && (page==3 || needsChannels));
    readChannels.setButtonText(reading ? "Reading..." : channelState==ChannelRead::failed ? "Retry channels" : "Read channels");
    readChannels.setEnabled(!reading && !session.patchPending() && !session.previewing() && devices.inputOpen() && devices.outputOpen());
    sendMode.setButtonText(session.routing.multi ? "Send Multi" : "Send Single");
    sendMode.setEnabled(session.armed && devices.inputOpen() && devices.outputOpen());
    mode.setEnabled(!session.patchPending());
    inputs.setEnabled(!simulated);
    outputs.setEnabled(!simulated);
    const bool ready=online && devices.outputOpen() && valid && !session.patchPending() && !session.previewing();
    arm.setEnabled(simulated || ready || !online);
    arm.setButtonText(simulated ? "Enable edits on Summit USB" : "Enable parameter output");
    arm.setToggleState(simulated || !online ? preferEdits : session.armed,dontSendNotification);
    fm.setEnabled(!simulated && !session.patchPending());
    usbEdits.setEnabled(!session.patchPending());
    usbEdits.setToggleState(!simulated && session.armed,dontSendNotification);
    usbEdits.setButtonText(simulated ? "Connect USB" : session.previewing() ? "File preview" :
        session.patchPending() ? "Switching..." : !ready ? "MIDI setup" : session.armed ? "USB edits on" : "USB edits off");
    usbEdits.setTooltip(simulated ? "Offline simulator active. Connect to the Summit MIDI input and output." :
        ready && devices.summitPair() ? "Toggle parameter output. Incoming MIDI, notes and performance controls stay active." :
        "Check input, output, mode, channels and parameter output in Settings.");
    disconnect.setButtonText(simulationOnline ? "Disconnect" : "Reconnect");
    disconnect.setVisible(page==3 && simulated);
    refresh.setVisible(page==3 && !simulated);
    monitorTone.setVisible(page==3 && !simulated);
    fullScalePads.setVisible(page==3 && !simulated);
    repaint();
}

void Studio::timerCallback() {
    const auto now = nowMs();
    if (!simulated) {
        const bool pending=session.patchPending();
        if (now - lastScan > 1250) refreshDevices(false);
        const auto contextBeforeInput=session.contextId;
        const auto beforeSingle=session.singleCheck();
        const auto beforeInit=session.initCheck();
        const auto beforeChannels=session.channelStatus();
        const auto beforeSlot=session.lastSlotCheck();
        const auto previousInput=session.lastPanelInput();
        const auto dropped = devices.takeDropped();
        if (dropped > 0) session.loss(dropped,now);
        bool backlog = true;
        for (int n=0;n<128;++n) {
            auto packet = devices.pop();
            if (!packet) { backlog = false; break; }
            if (dropped) continue;
            if (packet->partial) session.partial(packet->partial,packet->time);
            else session.receive(packet->bytes, packet->time);
        }
        if (auto input=session.lastPanelInput(); input && (!previousInput || input->revision!=previousInput->revision)) {
            const auto control=str(registry[input->id].label)+" on MIDI channel "+String(input->channel);
            if (input->sharedSlot)
                message(str(registry[input->id].label)+" "+String(*input->sharedSlot+1)+
                        " on shared MIDI. Showing the app's selected part. Choose separate channels to edit it.");
            else if (!input->part)
                message(control+" is outside the current route. Match the mode and channels in Settings.");
            else if (input->part!=part)
                message(control+" changed. Select Part "+(*input->part==Part::a ? "A" : "B")+" to see it.");
            else {
                noticeUntil=0;
                if (page==4) menus.follow(input->id);
            }
        }
        if (auto check=session.lastSlotCheck(); check && check->observed && (!beforeSlot || !beforeSlot->observed))
            message(slotSummary(*check));
        if (beforeChannels!=ChannelRead::received && session.channelStatus()==ChannelRead::received)
            message(channelSummary()+(session.routing.distinct() ? "   /   Separate channels" : "   /   Set A 2, B 3, Global 1 on Summit Settings 4/33."));
        if (beforeSingle!=session.singleCheck() || beforeInit!=session.initCheck()) readFeedbackUntil=now+4000;
        // Only neutralize gestures the app actually started on the old sound.
        if (contextBeforeInput!=session.contextId) releasePerformance();
        if (!backlog) {
            if (page!=2 && devices.inputOpen() && devices.outputOpen() && devices.summitPair())
                session.checkForSilentChanges(now);
            session.tick(now,[this](const CC& cc){ return devices.send(cc); },
                            [this](const ProgramChange& pc){ return devices.sendProgram(pc); },
                            [this](BufferMode buffer){ return devices.readCurrent(buffer); });
        }
        if (pending && !session.patchPending() && !session.patchOutput())
            message("Patch change interrupted. Check MIDI Monitor and the Summit display.");
    } else session.tick(now,{});
    if (!testingOnly && !Process::isForegroundProcess()) releasePerformance();
    updateTone();
    if (auto status=names.poll(); status.isNotEmpty()) {
        message(status);
        refreshPrograms();
    }
    if (result.valid() && result.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        try { message(result.get()); }
        catch (const std::exception& e) { message(String("Export failed. ") + e.what()); }
    }
    if (showingShapes() && session.connected && now-lastPaint<65) shapes.advance();
    if (now - lastPaint >= 65) {
        lastPaint = now;
        if (page == 1) monitor.update();
        if (page==4 && !menus.searching()) {
            if (auto* field=instrument.selectedField()) menus.select(*field);
        }
        sync();
    }
}

void Studio::resized() {
    auto r = getLocalBounds().reduced(24,0);
    auto top = r.removeFromTop(74);
    top.removeFromLeft(getWidth()<1110?136:205);
    const int widths[]{100,105,78,81,70,85};
    for (int index:{0,5,4,1,2,3}) {
        const int w=widths[index]+jlimit(0,23,(getWidth()-1110)/7);
        tabs[index].setBounds(top.removeFromLeft(w).reduced(3,19));
    }
    r.removeFromBottom(52);
    body = r.withTrimmedTop(12);
    toolbar = r.removeFromTop(62).reduced(0,13);
    auto actions = toolbar;
    auto place = [&](Component& c, int width) {
        c.setBounds(actions.removeFromRight(width));
        actions.removeFromRight(9);
    };
    place(restore,141);
    place(baseline,126);
    place(target,jlimit(128,212,128+(getWidth()-980)/5));
    usbEdits.setBounds(getWidth()-264,panelOnly?getHeight()-42:19,131,panelOnly?30:36);
    isolate.setBounds(getWidth()-125,panelOnly?getHeight()-42:19,101,panelOnly?30:36);
    zoom.setBounds(toolbar.withWidth(157));
    patchTitle.setBounds(panelOnly ? Rect(21,getHeight()-42,182,30) : toolbar.withTrimmedLeft(170).withWidth(182));
    auto strip=r.removeFromTop(42).withHeight(32);
    const bool compact=strip.getWidth()<1060;
    const int gap=compact ? 6 : 8;
    auto leftButton=[&](Component& c, int width) {
        c.setBounds(strip.removeFromLeft(width));
        strip.removeFromLeft(gap);
    };
    readPatch.setBounds(strip.removeFromRight(117));
    linkFile.setBounds(readPatch.getBounds());
    strip.removeFromRight(6);
    importFile.setBounds(strip.removeFromRight(97));
    strip.removeFromRight(6);
    lockPatches.setBounds(strip.removeFromRight(104));
    const int stepWidth=compact ? 67 : 82, loadWidth=compact ? 57 : 72;
    const int randomWidth=compact ? 74 : 86, undoWidth=compact ? 60 : 68;
    leftButton(backPatch,stepWidth);
    leftButton(bank,compact ? 84 : 100);
    leftButton(programs,jmin(295,strip.getWidth()-loadWidth-stepWidth-randomWidth-undoWidth-5*gap));
    leftButton(loadPatch,loadWidth);
    leftButton(patch,stepWidth);
    leftButton(randomPatch,randomWidth);
    leftButton(undoRandom,undoWidth);
    instrument.setVisible(page==0 && !detailed());
    for (auto& c:controls) c->setCompact(!detailed());
    if (!detailed()) {
        auto frame=panelOnly ? getLocalBounds().reduced(17,0).withTrimmedBottom(48)
                               : r.withTrimmedBottom(86);
        if (showingShapes()) {
            const int h=jlimit(102,202,roundToInt(frame.getHeight()*.235f));
            shapes.setBounds(frame.removeFromBottom(h).reduced(0,3));
        }
        instrument.setBounds(frame.expanded(12,0));
        instrument.setView(zoom.getSelectedId()-1);
        for (auto& c:controls) {
            auto bounds=instrument.controlBounds(c->id);
            c->setVisible(page==0 && !bounds.isEmpty());
            c->setBounds(bounds);
        }
        if (!selectionVisible()) {
            for (auto& c:controls)
                if (!c->getBounds().isEmpty()) { selected=c->id; break; }
        }
        auto actionBar=r.removeFromBottom(86).reduced(0,10).removeFromBottom(31);
        move.setBounds(actionBar.removeFromRight(110));
    } else {
        auto bar=r.removeFromBottom(48).reduced(0,8);
        previous.setBounds(bar.removeFromLeft(39));
        bar.removeFromLeft(86);
        next.setBounds(bar.removeFromLeft(39));
        move.setBounds(bar.removeFromRight(110));
        const int first=largePage*perPage;
        bool found=false;
        for (auto& c:controls) {
            const int slot=int(std::find(largeOrder.begin(),largeOrder.end(),c->id)-largeOrder.begin())-first;
            const bool visible=slot>=0 && slot<perPage;
            c->setVisible(page==0 && visible);
            if (!visible) continue;
            found |= c->id==selected;
            const int w=r.getWidth()/6, h=r.getHeight()/2;
            c->setBounds(r.getX()+w*(slot%6),r.getY()+h*(slot/6),w,h);
        }
        if (!found) selected=largeOrder[first];
    }
    updateDisplayControls();
    monitor.setBounds(body);
    menus.setBounds(body);
    modMap.setBounds(body);
    auto area = body.reduced(20, 0);
    area.removeFromTop(125);
    auto row = area.removeFromTop(35);
    for (auto* button : {&setA,&setB,&exportPair,&sample,&partial})
        button->setBounds(row.removeFromLeft(button==&setA || button==&setB ? 90 : 131).withTrimmedRight(8));
    area.removeFromTop(14);
    notes.setBounds(area.removeFromTop(34));
    area.removeFromTop(52);
    differences.setBounds(area.withTrimmedBottom(20));

    area = body.reduced(24,0);
    auto right = area.removeFromRight(area.getWidth()/2 - 31);
    area.removeFromRight(62);
    auto field = [](Rect rect, int y) { return rect.withY(rect.getY()+y).withHeight(36); };
    endpoint.setBounds(field(area, 83).withTrimmedRight(134));
    disconnect.setBounds(field(area,83).removeFromRight(124));
    refresh.setBounds(disconnect.getBounds());
    inputs.setBounds(field(area,163));
    outputs.setBounds(field(area,243));
    autoRead.setBounds(field(area,291));
    fetchNames.setBounds(field(area,453).withWidth(138));
    monitorTone.setBounds(field(area,453).withTrimmedLeft(154));
    mode.setBounds(field(right,83).withTrimmedRight(148));
    sendMode.setBounds(field(right,83).removeFromRight(138));
    global.setBounds(field(right,163).withTrimmedRight(294));
    readChannels.setBounds(page==0 ? Rect(getWidth()-162,getHeight()-43,138,34)
                                   : field(right,163).withTrimmedRight(148).removeFromRight(138));
    copyStatus.setBounds(field(right,163).removeFromRight(138));
    chA.setBounds(field(right,243).withWidth(right.getWidth()/2-6));
    chB.setBounds(field(right,243).withTrimmedLeft(right.getWidth()/2+6));
    fm.setBounds(field(right,304));
    arm.setBounds(field(right,345).withTrimmedRight(167));
    fullScalePads.setBounds(field(right,345).removeFromRight(162));
}

void Studio::paint(Graphics& g) {
    g.fillAll(background);
    if (!panelOnly) {
        g.setColour(edge);
        g.fillRect(24,73,getWidth()-48,1);
        Path summitMark;
        summitMark.startNewSubPath(25,46);
        summitMark.lineTo(38,24);
        summitMark.lineTo(51,46);
        summitMark.lineTo(40,46);
        summitMark.lineTo(52,24);
        summitMark.lineTo(65,46);
        g.setColour(mint);
        g.strokePath(summitMark, PathStrokeType(2.5f,PathStrokeType::curved,PathStrokeType::rounded));
        label(g,{77,15,getWidth()<1110?80:154,42},getWidth()<1110?"Summit":"Summit Studio",22,textColour,true);
    }
    const auto& route = session.routing;
    const bool online = session.connected;
    auto status = !route.valid() ? "Check channels" : simulated ?
        (online ? "Simulator" : "Simulator offline") :
        (!online ? "Input offline" : route.sharedMulti() ? "Shared channel" : session.armed ? "Output enabled" : session.patchOutput() ? "Patch output" :
         session.readPending() && !session.backgroundRead() ? "Reading..." : session.autoReading() ? "Auto-read" : devices.outputOpen() && !session.previewing() ? "Keys ready" : "Listening only");
    if (page!=0) {
        auto statusBox = Rect(getWidth()-194,20,136,34);
        g.setColour(online && route.valid() && !route.sharedMulti() ? simulated ? purple : mint : orange);
        g.fillEllipse(float(statusBox.getX()),33.f,8.f,8.f);
        label(g,statusBox.withTrimmedLeft(17),status,15,soft,true);
    }
    const auto& p = registry[selectedTarget()];
    const auto& state = session.get(part,selectedTarget());
    const auto routeName = String(route.multi ? part == Part::a ? "Multi A" : "Multi B" : "Single")
        + str("   ·   Ch ") + (route.channel(part) ? String(route.channel(part)) : str("—"))
        + (route.sharedMulti() ? " shared" : "") + (session.singleCheck()!=SingleCheck::none ? " ?" : "");
    const auto program = patchPosition();
    int changes=0, pending=0;
    for (int id=0;id<int(registry.size());++id) {
        if (!registry[id].editable() || registry[id].matrixSelector()) continue;
        changes += session.get(part,id).modified() ? 1 : 0;
        pending += session.get(part,id).pending ? 1 : 0;
    }
    String readInfo;
    if (session.singleCheck()==SingleCheck::retrying && session.readPending())
        readInfo="Retrying Single. Waiting for the Summit to return a Single sound.";
    else if (session.singleCheck()==SingleCheck::failed && !session.readPending())
        readInfo="Single unconfirmed. Check the Summit mode, part channels and CC/NRPN Rec+Tran. Click Single to retry.";
    else if (session.singleCheck()==SingleCheck::sent || session.singleCheck()==SingleCheck::retrying)
        readInfo=session.autoReading() ? "Single requested. Waiting for the Summit..." : "Single requested. Check the Summit or use Read patch.";
    else if (session.singleCheck()==SingleCheck::bufferOnly && session.initCheck()==InitCheck::none && nowMs()<readFeedbackUntil)
        readInfo="Single buffer received. The Summit reports its mode when you press Single or Multi on the instrument.";
    else if (session.initCheck()==InitCheck::sent && !session.autoReading() && !session.readPending())
        readInfo="Init requested. Click Read patch to check the sound returned by the Summit.";
    else if (session.initCheck()==InitCheck::different && !session.readPending())
        readInfo=route.multi ? "Summit returned a different sound. Check Bank/Patch Rec+Tran. Initialise will try another Bank D slot." :
                             "Single Init readback differs. Check the Summit is in Single mode and both ports match.";
    else if (session.initCheck()==InitCheck::matched && !route.multi && !session.readPending() && nowMs()<readFeedbackUntil)
        readInfo="Single Init readback matched the patch name and mapped controls. Saved patches are unchanged.";
    else if (session.readPending() && !session.backgroundRead()) readInfo="Reading the current patch from Summit...";
    else if (session.readStatus()==PatchRead::wrongMode)
        readInfo=route.multi ? "Received a Single. Select Multi on the Summit or use Settings > Send Multi, then retry." :
                               "Received a Multi. Select Single on the Summit or use Settings > Send Single, then retry.";
    else if (session.readStatus()==PatchRead::timedOut)
        readInfo=route.multi ? "No Multi reply. Check both ports, mode and channels in Settings, then click Retry read." :
                               "No Single reply. Check the Summit mode and USB ports, then retry.";
    else if (session.readStatus()==PatchRead::failed)
        readInfo="Could not request the patch. Check both Summit ports in Settings, then click Retry read.";
    const auto context = program + "    /    " + routeName + "    /    " + String(changes) + " changed"
        + (pending ? "    /    " + String(pending) + " pending" : "");
    auto bottom = getLocalBounds().reduced(24,0).removeFromBottom(52);
    if (panelOnly) {
        bottom=bottom.withLeft(patchTitle.getRight()+12).withRight(usbEdits.getX()-10);
        String selectedValue=selectionVisible() ? str(p.label)+"   "+valueText(p,state.value()) : zoom.getText();
        if (instrument.showingMenu()) selectedValue=instrument.displaySummary();
        else if (state.pending && selectionVisible()) selectedValue+=str(" → ")+valueText(p,state.pending);
        label(g,bottom,noticeUntil>nowMs()?notice:readInfo.isNotEmpty()?readInfo:context+"    /    "+selectedValue,15,soft,true);
        return;
    }
    if (page==0 && readChannels.isVisible()) bottom.removeFromRight(150);
    if (noticeUntil > nowMs()) label(g,bottom,notice,15,orange,true);
    else if (page==0 && readChannels.isVisible() && !route.distinct())
        label(g,bottom,"To return to Single, set PartA 2, PartB 3, Globl 1 on the Summit itself (Settings 4/33).",14,orange,true);
    else if (readInfo.isNotEmpty() && (page==0 || page==3 || page==4))
        label(g,bottom,readInfo,15,session.readPending()?blue:session.initCheck()==InitCheck::matched?mint:orange,true);
    else if (switchId>=0) {
        label(g,bottom,session.canEdit(part,switchId) ?
            "Click a choice or use Value -/+ to change it. Esc returns to the patch display." :
            "Viewing only. Check USB edits, the selected ports and the MIDI channels in Settings.",14,soft);
    }
    else if (page==0 && !detailed() && instrument.showingMenu()) {
        label(g,bottom,instrument.displaySummary(),14,mint,true);
    }
    else if (page==0 && route.sharedMulti()) {
        label(g,bottom,"For Single and menus, set Global 1, A 2, B 3 on Summit Settings page 4. Then click Read channels in app Settings.",14,orange);
    }
    else if (page==0 && !selectionVisible()) {
        label(g,bottom,"Double-click the panel background to return to the full Summit.",14,soft);
    }
    else if (page == 0) {
        label(g,bottom.removeFromLeft(126),p.address(),14,p.localOnly()?purple:mint,true);
        label(g,bottom.removeFromRight(233), session.canEdit(part,selectedTarget()) ?
            (state.pending ? (state.dispatched ? "Sent  /  unconfirmed" : "Queued") : str("Shift for fine  ·  Double-click to type"))
            : "Parameter output locked",14,state.pending ? orange : soft,false,Justification::centredRight);
        label(g,bottom,str(p.help),14,soft);
    } else label(g,bottom,patchText()+"    /    "+context,15,soft);
    if (page == 0) {
        auto infoArea=toolbar.withTrimmedLeft(364).withRight((target.isVisible()?target.getX():baseline.getX())-8);
        const auto compactContext=program+"  /  "+routeName;
        label(g,infoArea,infoArea.getWidth()<340 ? compactContext:context,15,textColour,true);
        if (!detailed()) {
            auto info=displayInfo();
            g.setColour(edge);
            g.fillRect(info.removeFromTop(1));
            if (instrument.showingMenu()) {
                auto lines=instrument.lines();
                auto screen=info.removeFromLeft(318).reduced(0,3);
                g.setColour(Colour(0xff12252e));
                g.fillRoundedRectangle(screen.toFloat(),5);
                g.setColour(Colour(0xffc5efff));
                g.setFont(Font(FontOptions(Font::getDefaultMonospacedFontName(),17,Font::plain)));
                auto rows=displayRows();
                for (const auto& line:lines) {
                    auto r=rows.removeFromTop(18);
                    if (instrument.soundPageCount() && line.endsWithChar('>')) {
                        g.setColour(mint.withAlpha(0.14f));
                        g.fillRoundedRectangle(r.expanded(5,0).toFloat(),3);
                        g.setColour(Colour(0xffc5efff));
                    }
                    g.drawFittedText(line,r,Justification::centredLeft,1);
                }
                info.removeFromLeft(20);
                if (instrument.soundPageCount()) {
                    label(g,info.removeFromTop(44),"Page",15,mint,true);
                    const auto* field=instrument.selectedField();
                    String hint="Click a row to edit.";
                    if (!field || field->parameter<0) hint="Adjust this row on the Summit.";
                    else if (registry[field->parameter].localOnly()) hint="This setting is local to the app.";
                    else if (!session.menuValue(part,*field)) hint="Read the patch to edit this row.";
                    else if (!session.firmware21 && registry[field->parameter].firmware=="2.1")
                        hint="Confirm firmware 2.1+ in Settings.";
                    else if (!session.canEdit(part,field->parameter)) hint="Parameter output is locked.";
                    hint+=simulated ? "   Esc to close." : "   Use Page on the Summit to move its screen.";
                    label(g,info.withTrimmedRight(simulated?118:0),hint,14,soft);
                    return;
                }
                if (switchId>=0) {
                    const auto& control=registry[switchId];
                    const auto& reading=session.get(part,switchId);
                    const auto statusText=reading.pending ? "Pending" : reading.live ? (simulated?"Simulator":"MIDI in") :
                        reading.snapshot ? "Patch" : "Choose a value";
                    label(g,info.removeFromTop(40),str(control.label)+"    /    "+control.address()+"    /    "+statusText,
                          16,reading.pending ? orange : mint,true);
                    return;
                }
                if (instrument.inspectingAnimate()) return;
                if (instrument.adjusting()) {
                    const auto& control=registry[instrument.adjustmentId()];
                    label(g,info.removeFromTop(40),str(control.name)+"    /    "+control.address(),16,mint,true);
                    label(g,info.withTrimmedRight(simulated?118:0),"Value −/+ or drag the encoder to adjust. Click the display to return.",14,soft);
                    return;
                }
                if (instrument.saving()) {
                    label(g,info.removeFromTop(40),session.hasCurrent() ?
                        "Last received sound only. Use Read patch to include recent edits." :
                        "Connect and read a patch to export its original data.",15,mint,true);
                    return;
                }
                label(g,info.removeFromTop(40),"Panel display    /    "+patchText(),16,mint,true);
                const auto* field=instrument.selectedField();
                const auto help=instrument.patchSelection() ?
                    str("Value −/+ loads a different patch or bank. Save any edits first.") :
                    field && field->parameter>=0 && registry[field->parameter].control==Control::matrix ?
                    str("Row 2 switches sources A/B    ·    Row 3 destination    ·    Row 4 depth    ·    Value −/+ to edit") : field ? (field->parameter>=0 && registry[field->parameter].editable() ?
                    str("Select a row    ·    Value −/+ or drag the encoder to edit    ·    ~ pending") :
                    str("Read only    ·    Page −/+ to browse    ·    Esc to close")) :
                    str("Page −/+ to browse    ·    Esc to close    ·    Mod Map for routes");
                label(g,info.withTrimmedRight(simulated?118:0),help,14,soft);
                return;
            }
            auto top=info.removeFromTop(40);
            if (!selectionVisible()) {
                label(g,top,zoom.getText(),18,textColour,true);
                label(g,info.withTrimmedRight(simulated?234:0).withTrimmedBottom(6),
                    zoom.getSelectedId()==8 ? "Drag the wheels. Pitch springs back. Use Hold to latch Animate pads."
                        : "Select a control for details.",14,soft);
                return;
            }
            label(g,top.removeFromLeft(244).withTrimmedRight(16),str(p.name),17,textColour,true);
            auto number=[&](const String& title, const String& value, Colour color, int width) {
                label(g,top.removeFromLeft(width),title+"   "+value,15,color,true);
            };
            if (p.id=="local_master") {
                if (simulated) number("Manual",state.local ? String(*state.local)+"%" : str("—"),purple,164);
                else number("Master","Hardware only",soft,210);
                const auto& level=session.get(part,findParameter("mixer_patch_level"));
                auto v=session.displayValue(part,"mixer_patch_level");
                number("Patch Level",v ? String(*v)+(level.pending?" pending":"") : str("—"),
                       level.pending ? orange : level.fromPatch() ? blue : textColour,210);
                label(g,info.withTrimmedRight(simulated?118:0),
                    simulated ? "M marks a manual estimate in the simulator. Edit Patch Level on Voice page 3." :
                    "The Summit does not report its Master Volume knob over MIDI. Patch Level is a separate setting on Voice page 3.",14,soft);
                return;
            }
            number(state.fromPatch()?"Patch":p.localOnly()?"Local":"Live",valueText(p,state.value()),state.fromPatch()?blue:p.localOnly()?purple:textColour,108);
            number("Ref",valueText(p,state.reference),purple,92);
            auto delta=state.value() && state.reference ? String(*state.value()-*state.reference) : str("—");
            number(str("Δ"),delta,state.modified()?orange:soft,78);
            number("Stored",valueText(p,state.stored),soft,105);
            number("Init",valueText(p,state.init),soft,78);
            number("Physical",valueText(p,state.physical),blue,128);
            if (state.pending) number("Edit",valueText(p,state.pending),orange,90);
            label(g,info.withTrimmedRight(simulated?234:0).withTrimmedBottom(6),
                simulated ? "Cyan = MIDI   /   Purple = local only   /   Orange = pending   /   Menus shows all 314 fields." :
                p.firmware=="2.1" && !session.firmware21 ? "Confirm Summit firmware 2.1 or later in Settings to enable this control." :
                session.hasCurrent() ? "Blue = current Summit patch   /   Cyan = MIDI   /   Purple = local only   /   Orange = pending" :
                session.activeMulti() ? "Blue = Multi backup   /   Select A or B to see the values for that part." :
                session.activeSingle() ? "Blue = Single backup   /   Cyan = MIDI   /   Purple = local only   /   Orange = pending" :
                session.readPending() ? "Waiting for patch values. You can leave parameter output locked." :
                !devices.inputOpen() || !devices.outputOpen() ? "Select the Summit MIDI input and output in Settings, or import a patch backup." :
                "Click Read patch or enable Auto-read in Settings. You can also send the current patch from Summit Backup.",14,soft);
            return;
        }
        label(g,previous.getBounds().withX(previous.getRight()).withWidth(86),
              String(largePage+1)+" / "+String(pageCount),15,textColour,true,Justification::centred);
        label(g,next.getBounds().translated(55,0).withWidth(getWidth()-500),
              str(p.name)+"    /    "+(p.localOnly()?"Local only":"MIDI")+"    /    "+str(p.range),
              14,p.localOnly()?purple:mint,true);
    }
    if (page == 2) {
        panel(g,body,"SYSEX CAPTURE     /     ONE CHANGE AT A TIME",mint);
        auto r = body.reduced(20,0).withTrimmedTop(40);
        label(g,r.removeFromTop(24),simulated ? "Use Test frame twice to try a comparison. Generated frames stay inside the simulator."
            : str("On Summit, open Settings → Backup. Select PCurrent or Mcurrent, choose USBport and press Go."),16);
        label(g,r.removeFromTop(24),"Pin the first complete frame with Set A. Change one value, repeat the transfer and choose Set B.",15,soft);
        auto& c = session.capture;
        label(g,r.removeFromTop(30),"Latest    " + String(c.latest().size()) + " bytes     /     A    " + String(c.a().size())
            + "     /     B    " + String(c.b().size()) + "           " + preview(c.latest(),14),15,purple,true);
        label(g,notes.getBounds().translated(0,43),"Byte differences    /    Candidate offsets only. Export includes the original frames.",14,soft);
    }
    if (page == 3) {
        auto left = body.withWidth(body.getWidth()/2-7);
        auto right = body.withTrimmedLeft(left.getWidth()+14);
        panel(g,left,"MIDI CONNECTION     /     SUMMIT STUDIO " SUMMIT_VERSION,mint);
        panel(g,right,"CHANNEL ROUTING",blue);
        auto fieldTitle = [&](Component& c, String s) { label(g,c.getBounds().translated(0,-29),s,14,soft,true); };
        fieldTitle(endpoint,"Source");
        fieldTitle(inputs,"MIDI input");
        fieldTitle(outputs,"MIDI output");
        fieldTitle(mode,"Patch mode");
        fieldTitle(global,"Global channel");
        fieldTitle(chA,"Part A");
        fieldTitle(chB,"Part B");
        auto info = left.reduced(24,0).withTrimmedTop(338);
        label(g,info.removeFromTop(28),simulated ? "Offline  /  No MIDI ports are open" :
            String("Input   ") + (devices.inputOpen()?"open":"closed") + "     /     Output   " + (devices.outputOpen()?"open":"closed"),16,mint,true);
        for (auto line : {"Use USB MIDI and match both Summit ports.",
                          "Set Local On and CC/NRPN to Rec+Tran.",
                          "Export pinned frames before changing settings."})
            label(g,info.removeFromTop(24),line,14,soft);
        info = right.reduced(24,0).withTrimmedTop(392);
        const bool confirmed=session.channelStatus()==ChannelRead::received;
        label(g,info.removeFromTop(24),channelSummary(),15,confirmed && route.distinct()?mint:orange,true);
        if (!simulated && !route.distinct()) {
            label(g,info.removeFromTop(24),"Channel conflict blocks the return to Single.",14,orange,true);
            label(g,info.removeFromTop(24),"On the synth, open Settings 4/33 and set",14,soft);
            label(g,info.removeFromTop(24),"PartA 2, PartB 3, Globl 1. Then click Read channels.",14,textColour,true);
        } else {
            label(g,info.removeFromTop(24),simulated ? "Simulator routing stays local." :
                  confirmed ? "Separate channels for Single and Multi." : "Click Read channels to check the instrument.",14,soft);
            label(g,info.removeFromTop(24),"These controls only set the app's MIDI routing.",14,soft);
            label(g,info.removeFromTop(24),"For patch changes set Bank/Patch to Rec+Tran.",14,soft);
        }
    }
}

bool Studio::testSoundPages() {
    // First rows observed on stock 126.778. User Waves and ClockRate have
    // no MIDI observation. Exercise their local page selection too.
    struct Menu { Byte section; std::vector<std::string_view> first; };
    const Menu soundMenus[]{
        {2,{"osc_common_diverge","osc_common_key_sync","oscillator_1_wave_more","oscillator_1_vsync",
            "oscillator_2_wave_more","oscillator_2_vsync","oscillator_3_wave_more","oscillator_3_vsync",""}},
        {3,{"amp_envelope_velocity","amp_envelope_delay","mod_envelope_1_velocity","mod_envelope_1_delay",
            "mod_envelope_2_velocity","mod_envelope_2_delay","animate_1_att","animate_2_att"}},
        {4,{"lfo_1_phase","lfo_1_fade_in_out","lfo_1_one_shot","lfo_2_phase","lfo_2_fade_in_out",
            "lfo_2_one_shot","lfo_3_wave","lfo_3_phase","lfo_4_wave","lfo_4_phase"}},
        {5,{"","arp_clock_type","arp_clock_swing","arp_velocity_mode"}},
        {7,{"voice_unison","voice_spread","voice_pre_glide","filter_post_drive","filter_dual_shape"}},
        {8,{"mixer_wet_level","chorus_mod_depth","chorus_lp","delay_sync_time","delay_lr_ratio",
            "lo_fi_delay_time_mode","reverb_pre_delay","reverb_size","reverb_low_pass"}}
    };
    auto section=[this](Byte number) {
        for (auto cc:{CC{0xb0,99,62},CC{0xb0,98,0},CC{0xb0,6,number}}) session.receive(cc,1);
    };
    for (const auto& menu:soundMenus) {
        section(menu.section);
        sync();
        const int count=int(menu.first.size());
        if (instrument.soundPageCount()!=count ||
            getComponentAt(valueUp.getBounds().getCentre())!=&valueUp ||
            getComponentAt(valueDown.getBounds().getCentre())!=&valueDown) return false;
        for (int i=0;i<count;++i) {
            auto& button=pageButtons[i];
            if (!button.isVisible() || getComponentAt(button.getBounds().getCentre())!=&button) return false;
            button.onClick();
            const auto number=String(i+1)+"/"+String(count);
            const auto* field=instrument.selectedField();
            if (!field || !instrument.lines()[0].endsWith(number) || !button.getToggleState()) return false;
            hardware::Oled location;
            if (!location.select(*field) || location.index()!=i) return false;
            if (menu.first[i].empty()) continue;
            const int id=findParameter(menu.first[i]);
            if (id<0 || field->parameter!=id) return false;
            pageButtons[(i+1)%count].onClick();
            section(menu.section);
            for (auto cc:encode(id,1,registry[id].low)) session.receive(cc,1);
            sync();
            if (!button.getToggleState() || instrument.selectedField()!=field) return false;
            section(0);
            sync();
            if (button.isVisible() || valueDown.isVisible() || valueUp.isVisible() ||
                menus.recall(str(field->menu))!=field) return false;
            section(menu.section);
            sync();
            if (!button.getToggleState() || instrument.selectedField()!=field) return false;
        }
    }
    // Section and second-row Value in one USB batch. Re-select the row
    // from the enlarged display and verify it is the actual edit target.
    section(8);
    for (auto cc:{CC{0xb0,99,25},CC{0xb0,98,44},CC{0xb0,6,1}}) session.receive(cc,1);
    sync();
    if (!pageButtons[5].getToggleState() || instrument.valueReadout()!="CrossFed") return false;
    auto clickRow=[this](int row) {
        const auto point=displayRows().getTopLeft().translated(28,row*18+8);
        if (getComponentAt(point)!=this) return false;
        mouseDown(MouseEvent{Desktop::getInstance().getMainMouseSource(),point.toFloat(),
            ModifierKeys::leftButtonModifier,1,0,0,0,0,this,this,{},point.toFloat(),{},1,false});
        return instrument.lines()[row].endsWithChar('>');
    };
    if (!clickRow(1) || instrument.valueReadout()!="Normal" || !clickRow(2) ||
        instrument.valueReadout()!="CrossFed" || valueUp.isEnabled() || valueDown.isEnabled()) return false;
    session.enable(true);
    sync();
    if (!valueUp.isEnabled() || !valueDown.isEnabled()) return false;
    valueDown.onClick();
    valueUp.onClick();
    return true;
}

bool Studio::smoke(const File& directory) {
    stopTimer();
    if (!session.routing.shared() || global.getSelectedId()!=1 || chA.getSelectedId()!=1 || chB.getSelectedId()!=1) return false;
    if (simulated || endpoint.getSelectedId()!=2 || !arm.getToggleState() || !autoRead.getToggleState() ||
        session.armed || session.autoReading() || names.loading() || randomPatch.isEnabled() || undoRandom.isEnabled()) return false;
    if (initialSlot()) return false;
    if (!channelSummary().contains("App only")) return false;
    chA.setSelectedId(2,sendNotificationSync);
    chB.setSelectedId(3,sendNotificationSync);
    if (usbChannels.shared() || usbChannels.a!=2 || usbChannels.b!=3) return false;
    chA.setSelectedId(1,sendNotificationSync);
    chB.setSelectedId(1,sendNotificationSync);
    if (!usbChannels.shared()) return false;
    mode.setSelectedId(2,sendNotificationSync);
    if (!session.routing.sharedMulti() || !session.routing.valid() || initialSlot()!=PatchSlot{4,127}) return false;
    mode.setSelectedId(1,sendNotificationSync);
    endpoint.setSelectedId(1,sendNotificationSync);
    if (session.routing.shared() || !menus.checkInventory() || !NoteMonitor::checkPitch()) return false;
    setVisible(true); // JUCE hit testing skips invisible roots, even offscreen.
    if (!directory.createDirectory()) return false;
    TemporaryFile scratch;
    if (!PatchNames::test(scratch.getFile())) {
        Logger::writeToLog("Patch name lookup check failed");
        return false;
    }
    scratch.getFile().deleteRecursively();
    if (patchTitle.getText().isEmpty() || patchTitle.getText()!=str(session.patchName)
        || !programs.getText().contains(patchTitle.getText()) || names.loading()) return false;
    {
        const auto saved=session.displayedSlot();
        if (!saved || !randomPatch.isEnabled() || undoRandom.isEnabled()) return false;
        randomPatch.onClick();
        if (!session.hasRandomUndo(part) || randomPatch.isEnabled() || undoRandom.isEnabled()) return false;
        auto drain=[this] {
            const auto start=nowMs();
            // Button timestamps use the real clock. Stay inside the edit
            // deadline even with both batches dispatched in simulated time.
            for (int t=0;t<=1650;t+=20) session.tick(start+t,{});
            sync();
        };
        drain();
        if (!undoRandom.isEnabled() || !randomPatch.isEnabled() || session.displayedSlot()!=saved) return false;
        undoRandom.onClick();
        drain();
        if (undoRandom.isEnabled() || session.displayedSlot()!=saved) return false;
        for (int id:editorIds) if (session.get(part,id).modified()) return false;
        session.simulatePatch(saved->number,nowMs(),saved->bank);
        sync();
    }
    patchTitle.setText("Studio test",sendNotificationSync);
    if (session.patchName!="Studio test") return false;
    move.onClick();
    if (!session.get(part,selectedTarget()).modified()) return false;
    for (auto& c : controls) {
        c->select();
        const auto& p=registry[session.knobTarget(part,c->id)];
        const auto& state=session.get(part,session.knobTarget(part,c->id));
        if (p.id=="local_master") {
            if (state.value() || valueText(p,state.value())!="HW" || valueText(p,42)!="M42") return false;
        } else if (!state.value()) return false;
        const int value=state.value()==p.low ? p.high : p.low;
        c->change(value);
        if (p.localOnly() ? state.local!=value || state.pending.has_value() : state.pending!=value) return false;
    }
    patch.onClick();
    if (session.patchName=="Studio test" || patchTitle.getText()!=str(session.patchName)) return false;
    if (destination()!=PatchSlot{1,1}) return false;
    bank.setSelectedId(3,sendNotificationSync);
    programs.setSelectedId(18,sendNotificationSync);
    if (session.displayedSlot()!=PatchSlot{1,1}) return false;
    loadPatch.onClick();
    if (session.displayedSlot()!=PatchSlot{3,17} || patchTitle.getText()!=str(session.patchName)) return false;
    backPatch.onClick();
    if (session.displayedSlot()!=PatchSlot{3,16}) return false;
    for (const auto& item:hardware::panelItems) if (item.shape==hardware::Shape::key) {
        auto box=instrument.itemBounds(item).toFloat();
        auto keyEvent=[&](float index,float height) {
            auto point=box.getRelativePoint(index/36.f,height);
            auto local=instrument.getLocalPoint(this,point);
            return MouseEvent{Desktop::getInstance().getMainMouseSource(),local,
                ModifierKeys::leftButtonModifier,1,0,0,0,0,&instrument,&instrument,{},local,{},1,false};
        };
        instrument.mouseDown(keyEvent(.5f,.9f));
        if (!session.keys()[36] || !instrument.keyPressed(KeyPress('1')) || !instrument.keyPressed(KeyPress('2')) ||
            session.indicators(part).animate!=std::array{1,1}) return false;
        instrument.mouseDrag(keyEvent(.84f,.35f));
        if (session.keys()[36] || !session.keys()[37]) return false;
        instrument.mouseDrag(keyEvent(35.5f,.9f));
        if (session.keys()[37] || !session.keys()[96]) return false;
        instrument.mouseUp(keyEvent(35.5f,.9f));
        if (session.keys()!=Session::Keys{} || session.indicators(part).animate!=std::array{0,0} ||
            instrument.keyPressed(KeyPress('1'))) return false;
    }
    for (auto& item:hardware::panelItems) if (item.access=="program_change") {
        const auto point=instrument.itemBounds(item).getCentre();
        if (getComponentAt(point)!=&instrument) return false;
        const auto local=instrument.getLocalPoint(this,point).toFloat();
        instrument.mouseDown(MouseEvent{Desktop::getInstance().getMainMouseSource(),local,
            ModifierKeys::leftButtonModifier,1,0,0,0,0,&instrument,&instrument,{},local,{},1,false});
        if (session.displayedSlot()!=PatchSlot{3,item.name=="Patch -" ? 15 : 16}) return false;
    }
    patch.onClick();
    if (session.displayedSlot()!=PatchSlot{3,17}) return false;
    for (auto& item:hardware::panelItems) if (item.context=="Menu selection" || item.name=="Save") {
        const auto point=instrument.itemBounds(item).getCentre();
        if (getComponentAt(point)!=&instrument) return false;
        const auto local=instrument.getLocalPoint(this,point).toFloat();
        instrument.mouseDown(MouseEvent{Desktop::getInstance().getMainMouseSource(),local,
            ModifierKeys::leftButtonModifier,1,0,0,0,0,&instrument,&instrument,{},local,{},1,false});
        if (page!=0 || !instrument.showingMenu() || menus.isVisible() || instrument.lines()[0].isEmpty()) return false;
        if (item.name=="Osc" && !instrument.lines()[1].contains("Diverge")) return false;
        if (item.name=="Save" && (!exportSound.isVisible() || exportSound.isEnabled())) return false;
        if (item.name=="Mod" && !instrument.lines()[0].contains("Slot 1")) return false;
        instrument.closeDisplay();
    }
    auto hit=[&](std::string_view section,std::string_view name,int raw=-1) {
        for (const auto& item:hardware::panelItems) if (item.section==section && item.name==name) {
            auto bounds=raw<0 ? instrument.itemBounds(item) : instrument.optionBounds(item,raw);
            auto point=bounds.getCentre();
            if (bounds.isEmpty()) return false;
            auto* component=getComponentAt(point);
            if (component!=&instrument)
                return false;
            auto local=instrument.getLocalPoint(this,point).toFloat();
            MouseEvent event{Desktop::getInstance().getMainMouseSource(),local,
                ModifierKeys::leftButtonModifier,1,0,0,0,0,&instrument,&instrument,{},local,{},1,false};
            instrument.mouseDown(event);
            instrument.mouseUp(event);
            return instrument.showingMenu();
        }
        return false;
    };
    auto turnValue=[&](int dy) {
        for (const auto& item:hardware::panelItems) if (item.shape==hardware::Shape::encoder) {
            auto point=instrument.itemBounds(item).getCentre();
            if (getComponentAt(point)!=&instrument) return false;
            auto local=instrument.getLocalPoint(this,point).toFloat();
            MouseEvent down{Desktop::getInstance().getMainMouseSource(),local,
                ModifierKeys::leftButtonModifier,1,0,0,0,0,&instrument,&instrument,{},local,{},1,false};
            instrument.mouseDown(down);
            auto up=down.withNewPosition(local.translated(0,float(dy)));
            const auto slot=session.displayedSlot();
            instrument.mouseDrag(up);
            sync();
            if (instrument.patchSelection() && (session.displayedSlot()!=slot ||
                !instrument.lines()[1].contains(instrument.valueReadout()))) return false;
            instrument.mouseUp(up);
            sync();
            return true;
        }
        return false;
    };
    sync();
    if (instrument.valueReadout()!="017" || !turnValue(-14) || session.displayedSlot()!=PatchSlot{3,19} ||
        instrument.valueReadout()!="019" || !turnValue(14) || session.displayedSlot()!=PatchSlot{3,17}) {
        Logger::writeToLog("Value drag failed on patch display / "+instrument.valueReadout());
        return false;
    }
    if (!instrument.lines()[0].endsWith("1/1") || !instrument.lines()[1].startsWith("Patch ") ||
        !instrument.lines()[1].contains("017") || !instrument.lines()[2].startsWith("Bank ") ||
        !instrument.lines()[3].contains("Category   All")) return false;
    // Row keys also recall the patch display. Use the normal patch-change path.
    if (!hit("Menu","Value +") || session.displayedSlot()!=PatchSlot{3,18} ||
        !hit("Menu","Value -") || session.displayedSlot()!=PatchSlot{3,17} ||
        !hit("Menu","Row 2") || !instrument.lines()[1].contains("Patch") ||
        !hit("Menu","Value +") || session.displayedSlot()!=PatchSlot{3,18} ||
        !hit("Menu","Value -") || session.displayedSlot()!=PatchSlot{3,17} ||
        !hit("Menu","Row 3") || instrument.valueReadout()!="C" ||
        !hit("Menu","Value -") || session.displayedSlot()!=PatchSlot{2,17} || instrument.valueReadout()!="B" ||
        !hit("Menu","Value +") || session.displayedSlot()!=PatchSlot{3,17} ||
        !hit("Menu","Row 4") || !instrument.lines()[3].endsWith(">")) return false;
    instrument.closeDisplay();
    session.simulateMove(part,findParameter("voice_unison"),4,nowMs());
    if (!hit("Menu","Voice") || instrument.valueReadout()!="8" || !instrument.lines()[1].contains("Unison") ||
        !turnValue(4) || instrument.valueReadout()!="4" || !hit("Menu","Row 3") ||
        !instrument.lines()[2].contains("UniDetune") || !hit("Menu","Page Next") ||
        !instrument.lines()[1].contains("Spread")) {
        Logger::writeToLog("Value drag failed on Voice page / "+instrument.valueReadout());
        return false;
    }
    instrument.closeDisplay();
    for (const auto& item:hardware::panelItems) if (item.shape==hardware::Shape::wheel) {
        auto bounds=instrument.itemBounds(item);
        auto local=instrument.getLocalPoint(this,bounds.getCentre().withY(bounds.getY()+2)).toFloat();
        MouseEvent event{Desktop::getInstance().getMainMouseSource(),local,
            ModifierKeys::leftButtonModifier,1,0,0,0,0,&instrument,&instrument,{},local,{},1,false};
        instrument.mouseDown(event);
        const bool pitch=item.name=="Pitch";
        const auto before=session.indicators(part).wheels;
        if (pitch ? before.pitch!=16383 : before.modulation!=127) return false;
        instrument.mouseUp(event);
        const auto after=session.indicators(part).wheels;
        if (pitch ? after.pitch!=8192 : after.modulation!=127) return false;
        instrument.mouseDoubleClick(event);
        if (session.indicators(part).wheels!=PerformanceState{}) return false;
    }
    if (!hit("Animate","Hold") || !hit("Animate","Animate 2") || session.indicators(part).animate[1]!=1 ||
        !hit("Animate","Hold") || session.indicators(part).animate[1]!=0) return false;
    if (!hit("Menu","Mod") || !hit("Menu","Page Next") || !instrument.lines()[0].contains("Slot 2")) return false;
    if (!hit("Menu","Page Previous") || !instrument.lines()[0].contains("Slot 1")) return false;
    if (instrument.selectedField()!=matrixFields()[0][sourceA] || instrument.valueReadout()!="LFO1+/-" ||
        !hit("Menu","Row 2") || instrument.selectedField()!=matrixFields()[0][sourceB] ||
        instrument.valueReadout()!="ModWheel" || !hit("Menu","Row 3") ||
        instrument.selectedField()!=matrixFields()[0][destinationColumn] || instrument.valueReadout()!="FiltFreq" ||
        !hit("Menu","Row 4") || instrument.selectedField()!=matrixFields()[0][depthColumn] ||
        instrument.valueReadout()!="+32") {
        Logger::writeToLog("Matrix Value display / "+instrument.valueReadout());
        return false;
    }
    show(0);
    if (!shapes.isVisible() || !instrument.isVisible()) return false;
    const auto cutoffId=findParameter("filter_frequency");
    const auto initial=session.displayValue(part,"filter_frequency");
    const auto pos=shapes.getLocalBounds().toFloat().getRelativePoint(.17f,.55f);
    MouseEvent sweep{Desktop::getInstance().getMainMouseSource(),pos,ModifierKeys::leftButtonModifier,
        1,0,0,0,0,&shapes,&shapes,{},pos,{},1,false};
    shapes.mouseDown(sweep);
    shapes.mouseUp(sweep);
    if (!initial || session.displayValue(part,"filter_frequency")==initial || !session.get(part,cutoffId).pending) return false;
    instrument.onEdit(cutoffId,*initial);
    show(0);
    if (!shapes.isVisible() || instrument.getBounds().intersects(shapes.getBounds())) return false;
    if (!hit("Menu","Osc") || !hit("Menu","Page Next") || !instrument.lines()[1].contains("KeySync")
        || !hit("Menu","Row 3") || !instrument.lines()[2].endsWith(">")) return false;
    const auto before=session.indicators(part);
    if (!hit("Voice","Voice Mode") || !instrument.lines()[1].contains("Voice Mode")) return false;
    {
        FileOutputStream out(directory.getChildFile("switch-choices.png"));
        if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed() ||
            !PNGImageFormat().writeImageToStream(createComponentSnapshot(getLocalBounds()),out)) return false;
    }
    if (!hit("LFO 1","Type") || !instrument.lines()[1].contains("Type")) return false;
    const auto after=session.indicators(part);
    if (before.voice==after.voice || before.lfoType[0]==after.lfoType[0]) return false;
    if (!hit("Animate","Animate 1") || !instrument.lines()[1].contains("1 route")) return false;
    if (session.indicators(part).animate[0]!=0 || !instrument.lines()[2].contains("Osc1Shpe") ||
        !hit("Animate","Animate 2") || !instrument.lines()[2].contains("Rev Lev")) return false;
    if (!hit("Mod Envelopes","Select") || !instrument.lines()[0].contains("MOD ENVELOPE")) return false;
    if (!hit("Mod Envelopes","Select") || !keyPressed(KeyPress(KeyPress::escapeKey))) return false;
    show(5);
    auto setChoice=[this](String id,int value) {
        auto* box=dynamic_cast<ComboBox*>(modMap.findChildWithID(id));
        if (!box || !box->isEnabled() || !box->isVisible()) return false;
        box->setSelectedId(value+1,sendNotificationSync);
        return box->getSelectedId()==value+1;
    };
    auto* depth=dynamic_cast<Slider*>(modMap.findChildWithID("depth"));
    if (!depth || !depth->isEnabled() || !setChoice("slot",19) || !setChoice("Source A",7) ||
        !setChoice("Source B",1) || !setChoice("Destination",11)) return false;
    depth->setValue(-24,sendNotificationSync);
    const auto fx=session.routes(part)[19];
    if (fx.a!="Animate1" || fx.b!="ModWheel" || fx.destination!="Rev HPF" || fx.depth!=-24) return false;
    if (!setChoice("slot",0) || depth->getValue()!=32) return false;
    modMap.inspect(16);
    if (page!=0 || !instrument.lines()[0].contains("FxSlot 1") || !instrument.lines()[1].contains("Animate2")) return false;
    instrument.closeDisplay();
    menus.open("Osc");
    controls.front()->select();
    sample.onClick();
    setA.onClick();
    sample.onClick();
    setB.onClick();
    if (session.capture.a().empty() || session.capture.b().empty()) return false;
    move.onClick();
    noticeUntil = 0;
    for (int width : {980,1560,1160}) {
        setSize(width,width==980 ? 660 : width==1560 ? 794 : 750);
        show(0);
        if (getComponentAt(randomPatch.getBounds().getCentre())!=&randomPatch ||
            getComponentAt(undoRandom.getBounds().getCentre())!=&undoRandom ||
            undoRandom.getRight()>=lockPatches.getX() || programs.getWidth()<140) return false;
        int targets=0;
        for (const auto& item:hardware::panelItems) if (item.shape==hardware::Shape::button) {
            const auto point=instrument.itemBounds(item).getCentre();
            auto* recipient=getComponentAt(point);
            const auto* child=dynamic_cast<ParameterView*>(recipient);
            if (item.id>=0 ? (!child || child->id!=item.id) :
                (recipient!=&instrument || instrument.buttonAt(instrument.getLocalPoint(this,point))!=&item)) {
                Logger::writeToLog("Button target failed / "+str(item.section)+" / "+str(item.name));
                return false;
            }
            ++targets;
        }
        if (targets!=66) return false;
        if (width==1560) {
            setSize(1560,952);
            session.simulateMove(part,findParameter("voice_unison"),3,nowMs());
            instrument.onKey(60,103);
            if (instrument.activeLights()!=std::array{4,0}) return false;
            shapes.advance(.18);
            {
                FileOutputStream out(directory.getChildFile("front-panel.png"));
                if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed() ||
                    !PNGImageFormat().writeImageToStream(createComponentSnapshot(getLocalBounds()),out)) return false;
            }
            if (!hit("Menu","Voice") || !instrument.lines()[1].contains("Spread") ||
                !pageButtons[1].getToggleState()) return false;
            pageButtons[0].onClick();
            if (instrument.valueReadout()!="4" || instrument.activeLights()!=std::array{4,0}) return false;
            {
                FileOutputStream out(directory.getChildFile("unison.png"));
                if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed() ||
                    !PNGImageFormat().writeImageToStream(createComponentSnapshot(getLocalBounds()),out)) return false;
            }
            instrument.closeDisplay();
            instrument.onKey(-1,0);
            if (instrument.activeLights()!=std::array{0,0}) return false;
            setSize(1560,794);
            show(0);
            if (!hit("Menu","Osc")) return false;
            FileOutputStream out(directory.getChildFile("osc-display.png"));
            if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed() ||
                !PNGImageFormat().writeImageToStream(createComponentSnapshot(getLocalBounds()),out)) return false;
            instrument.closeDisplay();
        }
        for (int i=0;i<int(tabs.size());++i) {
            show(i);
            auto image = createComponentSnapshot(getLocalBounds());
            FileOutputStream out(directory.getChildFile(String(width)+"-"+String(i)+".png"));
            if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed() || !PNGImageFormat().writeImageToStream(image,out)) return false;
        }
    }
    show(0);
    constexpr int expectedCounts[] {0,56,1,7,18,13,4,13,0};
    for (int z : {1,2,3,4,5,6,7,8,99}) {
        zoom.setSelectedId(z,sendNotificationSync);
        const int count=int(std::count_if(controls.begin(),controls.end(),[](auto& c){return c->isVisible();}));
        if (count != (z==99 ? 12 : expectedCounts[z])) return false;
        if ((count>0) != selectionVisible() || (!count && restore.isEnabled())) return false;
        auto image=createComponentSnapshot(getLocalBounds());
        if (!image.isValid()) return false;
        FileOutputStream out(directory.getChildFile("panel-"+String(z)+".png"));
        if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed() || !PNGImageFormat().writeImageToStream(image,out)) return false;
        for (auto& c : controls) {
            if (z==1 && !c->isVisible()) return false;
            if (c->isVisible() && !getLocalBounds().contains(c->getBounds())) return false;
            if (c->isVisible() && getComponentAt(c->getBounds().getCentre()) != c.get()) {
                Logger::writeToLog("Missed control " + str(registry[session.knobTarget(part,c->id)].name) + " in view " + String(z));
                return false;
            }
        }
    }
    std::array<bool,registry.size()> seen{};
    for (int i=0;i<pageCount;++i) {
        for (auto& c:controls) if (c->isVisible()) {
            if (seen[c->id] || getComponentAt(c->getBounds().getCentre())!=c.get()) return false;
            seen[c->id]=true;
        }
        next.onClick();
    }
    for (int id:controlIds) if (!seen[id]) return false;
    zoom.setSelectedId(1,sendNotificationSync);
    isolate.onClick();
    if (zoom.isVisible() || tabs[0].isVisible() || !instrument.isVisible()) return false;
    setSize(2100,706);
    {
        auto image=createComponentSnapshot(getLocalBounds());
        FileOutputStream out(directory.getChildFile("summit.png"));
        if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed() || !PNGImageFormat().writeImageToStream(image,out)) return false;
    }
    if (!keyPressed(KeyPress(KeyPress::escapeKey)) || !zoom.isVisible() || !tabs[0].isVisible()) return false;
    for (const auto& item:hardware::panelItems) if (item.name=="Compare") {
        const auto local=instrument.getLocalPoint(this,instrument.itemBounds(item).getCentre()).toFloat();
        MouseEvent press{Desktop::getInstance().getMainMouseSource(),local,
            ModifierKeys::leftButtonModifier,1,0,0,0,0,&instrument,&instrument,{},local,{},1,false};
        instrument.mouseDown(press);
        if (!comparing) return false;
        instrument.mouseUp(press);
        if (comparing) return false;
    }
    hit("Master","Initialise");
    if (instrument.showingMenu() || session.patchName!="Init Patch" || session.routes(part)[1].depth!=0 ||
        session.displayedSlot()!=PatchSlot{4,0}) return false;
    if (!hit("Master","Multi") || !session.routing.multi || !instrument.lines()[0].endsWith("1/4") ||
        !instrument.lines()[2].startsWith("MultiPatch ") || !instrument.lines()[3].startsWith("MultiBank ")) return false;
    for (int n:{2,3,4,4}) if (!hit("Menu","Page Next") || !instrument.lines()[0].endsWith(String(n)+"/4")) return false;
    for (int n:{3,2,1,1}) if (!hit("Menu","Page Previous") || !instrument.lines()[0].endsWith(String(n)+"/4")) return false;
    for (auto [name,layout]:{std::pair{"Layer",0},{"Split",1},{"Dual",2}})
        if (!hit("Multimode",name) || session.indicators(part).multiMode!=layout) return false;
    hit("Multipart Control","B");
    if (part!=Part::b) return false;
    hit("Multipart Control","A");
    if (part!=Part::a) return false;
    if (!hit("Master","Single") || session.routing.multi) return false;
    mode.setSelectedId(2,sendNotificationSync);
    target.setSelectedId(2,sendNotificationSync);
    if (part != Part::b || !session.routing.multi) return false;
    disconnect.onClick();
    if (session.connected || session.armed) return false;
    disconnect.onClick();
    if (!session.connected || !session.armed) return false;
    mode.setSelectedId(1,sendNotificationSync);
    simulated=false;
    endpoint.setSelectedId(2,dontSendNotification);
    // Exercise actual JUCE targets with an in-memory MIDI sink. No port is opened.
    struct Switch { const char *group,*name,*parameter; };
    constexpr Switch switches[]{
        {"FM","Osc 3 to Osc 1 Source","fm_osc3_1_source"},
        {"FM","Osc 1 to Osc 2 Source","fm_osc1_2_source"},
        {"FM","Osc 2 to Osc 3 Source","fm_osc2_3_source"},
        {"Amp Envelope","Loop","amp_envelope_loop"},
        {"Mod Envelopes","Loop","mod_envelope_1_loop"},
        {"Mod Envelopes","Loop","mod_envelope_2_loop"},
        {"LFO 3 and 4","Select","lfo_3_4_select"},
        {"LFO 3 and 4","Type","lfo_3_wave"}, {"LFO 3 and 4","Type","lfo_4_wave"},
        {"LFO 3 and 4","Sync","lfo_3_sync"}, {"LFO 3 and 4","Sync","lfo_4_sync"},
        {"Voice","Voice Mode","voice_mode"}, {"Arp","Arp On","arp_clock_on"},
        {"Arp","Key Latch","arp_clock_key_latch"},
        {"Oscillator 1","Wave","oscillator_1_wave"}, {"Oscillator 1","Range","oscillator_1_range"},
        {"Oscillator 1","Source","oscillator_1_shape_source"},
        {"Oscillator 2","Wave","oscillator_2_wave"}, {"Oscillator 2","Range","oscillator_2_range"},
        {"Oscillator 2","Source","oscillator_2_shape_source"},
        {"Oscillator 3","Wave","oscillator_3_wave"}, {"Oscillator 3","Range","oscillator_3_range"},
        {"Oscillator 3","Source","oscillator_3_shape_source"},
        {"LFO 1","Type","lfo_1_wave"}, {"LFO 1","Range","lfo_1_range"},
        {"LFO 2","Type","lfo_2_wave"}, {"LFO 2","Range","lfo_2_range"},
        {"Filter","Source","filter_env_select"}, {"Filter","Shape","filter_shape"},
        {"Filter","Slope","filter_slope"}, {"Mod Envelopes","Select","mod_envelope_select"},
        {"Chorus","Type","chorus_type"}, {"Delay","Sync","delay_sync"},
        {"Reverb","Size","reverb_type"}, {"Effects","Bypass","effects_master_bypass"}
    };
    for (auto [group,name,key]:switches) {
        const int id=findParameter(key);
        if (id<0) return false;
        const auto& param=registry[id];
        const bool choices=param.high>1 || std::string_view(name)=="Source" ||
                           std::string_view(name)=="Slope" || std::string_view(name)=="Select";
        for (int raw=choices ? param.low-1 : -1; raw<=(choices ? param.high : -1); ++raw) {
            const int requested=raw<param.low ? param.low+1 : raw;
            session.configure({},false,true,true,0);
            session.enable(true);
            session.receive(ProgramChange{0xc0,8},0);
            if (param.id=="mod_envelope_2_loop" || param.id.starts_with("lfo_4_")) {
                const auto selector=param.id=="mod_envelope_2_loop" ? "mod_envelope_select" : "lfo_3_4_select";
                for (auto cc:encode(findParameter(selector),1,1)) session.receive(cc,1);
            }
            const auto received=encode(id,1,requested==param.low ? param.high : param.low);
            for (auto cc:received) session.receive(cc,1);
            sync();
            const bool clicked=hit(group,name,raw<param.low ? -1 : raw);
            std::vector<CC> sent;
            auto collect=[&](CC cc){sent.push_back(cc); return true;};
            auto t=nowMs();
            session.tick(t,collect);
            if (!clicked || sent!=encode(id,1,requested) || session.displayValue(part,key)!=requested) {
                Logger::writeToLog("Switch click failed / "+str(key)+" / "+String(raw));
                return false;
            }
            for (auto cc:received) session.receive(cc,t+1);
            sync();
            session.tick(t+100,collect);
            if (sent!=encode(id,1,requested) || session.get(part,id).pending ||
                session.displayValue(part,key)!=received.back()[2]) return false;
            if (id==findParameter("oscillator_1_wave") && requested==1) {
                if (instrument.lines()[2]!="Sine" || instrument.valueReadout()!="Sine" || switchId!=id || !switchButtons[0].getToggleState() ||
                    !switchButtons[2].isVisible() || switchButtons[2].getButtonText()!="Saw") return false;
                switchButtons[2].onClick();
                if (session.indicators(part).wave[0]!=2 || !switchButtons[2].getToggleState()) return false;
                session.enable(false);
                sync();
                if (switchButtons[2].isEnabled() || session.indicators(part).wave[0]!=0) return false;
            }
        }
    }
    // A hardware menu change opens its page and selects its row. Value edits
    // that row, leaving the page and the unrelated panel knob alone.
    for (const auto& field:menuFields) {
        if (field.parameter<0 || (registry[field.parameter].control!=Control::menu &&
            registry[field.parameter].control!=Control::matrix)) continue;
        const int id=field.parameter;
        const auto& p=registry[id];
        session.configure({},false,true,true,0);
        session.enable(true);
        for (auto cc:encode(id,1,p.low)) session.receive(cc,1);
        sync();
        if (!menus.follow(id) || instrument.selectedField()!=&field ||
            instrument.valueReadout()!=hardware::oledValue(session,part,field) || !hit("Menu","Value +") ||
            session.menuValue(part,field)!=p.low+1 || instrument.valueReadout()!=hardware::oledValue(session,part,field) ||
            !hit("Menu","Value -") ||
            session.menuValue(part,field)!=p.low) {
            Logger::writeToLog("Menu value failed / "+str(p.id));
            return false;
        }
    }
    // A knob temporarily takes over the readout. Value edits the visible
    // parameter and the previous page and its selection survive the timeout.
    session.configure({},false,true,true,0);
    session.enable(true);
    auto receiveValue=[&](const char* id,int value) {
        for (auto cc:encode(findParameter(id),1,value)) session.receive(cc,nowMs());
        sync();
    };
    receiveValue("voice_unison",4);
    if (instrument.valueReadout()!="8" || !instrument.lines()[1].contains("Unison") ||
        !instrument.displaySummary().contains("Unison    8")) return false;
    receiveValue("filter_resonance",61);
    if (!instrument.adjusting() || instrument.valueReadout()!="61" || !turnValue(-4) ||
        instrument.valueReadout()!="62" || session.displayValue(part,"voice_unison")!=4 ||
        !hit("Menu","Value -") || instrument.valueReadout()!="61") {
        Logger::writeToLog("Knob readout / "+instrument.valueReadout());
        return false;
    }
    instrument.setDisplay(session,part,patchText(),nowMs()+2000);
    if (instrument.adjusting() || instrument.valueReadout()!="8" || !instrument.lines()[1].contains("Unison")) return false;
    receiveValue("oscillator_2_wave",4);
    if (!instrument.lines()[0].endsWith("5/9") || !instrument.lines()[1].contains("WaveMore")) return false;
    // Both octave buttons and the enlarged choices share one signed parameter.
    session.configure({},false,true,true,0);
    session.enable(true);
    const auto octave=findParameter("voice_keyboard_octave");
    auto octaveTime=nowMs();
    for (int delta:{-1,1}) {
        for (auto cc:encode(octave,1,64)) session.receive(cc,octaveTime++);
        sync();
        if (!hit("Performance",delta<0 ? "Octave -" : "Octave +") ||
            !switchButtons[3+delta].getToggleState()) return false;
        std::vector<CC> sent;
        session.tick(octaveTime+=100,[&](CC cc){ sent.push_back(cc); return true; });
        if (sent!=encode(octave,1,64+delta) || !hit("Menu",delta<0 ? "Value +" : "Value -") ||
            session.indicators(part).octave!=64) return false;
    }
    // An absolute depth can be entered before the first patch response.
    session.configure({},false,true,true,0);
    session.enable(true);
    show(5);
    if (!setChoice("slot",15)) return false;
    auto* entry=dynamic_cast<TextEditor*>(modMap.findChildWithID("newDepth"));
    if (!entry || !entry->isVisible() || !entry->isEnabled()) return false;
    entry->setText("-65",false);
    entry->onReturnKey();
    if (session.routes(part)[15].depth) return false;
    entry->setText("-64",false);
    entry->onReturnKey();
    if (!depth->isVisible() || depth->getValue()!=-64 || session.routes(part)[15].depth!=-64) return false;
    show(0);
    // Glide is a child component and must accept consecutive presses, including double-clicks.
    session.configure({},false,true,true,0);
    session.enable(true);
    session.receive(CC{0xb0,35,0},1);
    sync();
    for (int click:{1,2}) {
        auto point=instrument.controlBounds(findParameter("glide_on")).getCentre();
        auto* view=dynamic_cast<ParameterView*>(getComponentAt(point));
        if (!view || view->id!=findParameter("glide_on")) return false;
        auto local=view->getLocalPoint(this,point).toFloat();
        MouseEvent event{Desktop::getInstance().getMainMouseSource(),local,
            ModifierKeys::leftButtonModifier,1,0,0,0,0,view,view,{},local,{},click,false};
        view->mouseDown(event);
        view->mouseUp(event);
        if (session.indicators(part).glide!=(click==1 ? 1 : 0)) return false;
    }
    // No cache, network request, incoming MIDI or manual refresh on first opening USB.
    for (bool multi : {true,false}) {
        session.configure({multi,1,2,3},false,false,false,0);
        sync();
        for (int b=1;b<=4;++b) {
            bank.setSelectedId(b,sendNotificationSync);
            if (programs.getNumItems()!=128 || names.loading()) return false;
            for (int n=0;n<128;++n) {
                const auto name=names.lookup(multi,{b,n});
                if (name.trim().isEmpty() || !programs.getItemText(n).endsWith(name)) return false;
            }
        }
    }
    session.configure({},false,true,true,0);
    sync();
    if (!patch.isVisible() || !readPatch.isVisible() || patchText()!="Choose a patch") return false;
    // Exercise actual panel hit targets, menu receive and closing with a
    // synthetic USB session. No MIDI endpoint is opened in the desktop test.
    {
        instrument.resetPages();
        const auto real=instrument.onScreenButton;
        std::vector<std::string_view> clicks;
        instrument.onScreenButton=[&](std::string_view name){ clicks.push_back(name); };
        const char* headings[]{"OSC COMN 1","AMP ENVELOPE","LFO 1","CLOCK","Slot 1","VOICE","FX GLOBAL","FxSlot 1","SYSTEM"};
        const char* pages[]{"1/9","1/8","1/10","1/4","","1/5","1/9","","1/33"};
        for (int i=0;i<9;++i) {
            auto name=summitScreens[size_t(i+2)];
            clicks.clear();
            if (!hit("Menu",name) || !instrument.lines()[0].contains(headings[i]) ||
                !instrument.lines()[0].endsWith(pages[i]) || hit("Menu",name) ||
                clicks!=std::vector<std::string_view>{name,"Single"}) {
                Logger::writeToLog("Panel menu click failed for "+str(name)+" / "+instrument.lines()[0]);
                return false;
            }
            session.receive(CC{0xb0,99,62},0);
            session.receive(CC{0xb0,98,0},0);
            session.receive(CC{0xb0,6,Byte(i+2)},0);
            sync();
            if (!instrument.lines()[0].contains(headings[i])) return false;
            session.receive(CC{0xb0,6,0},0);
            sync();
            if (instrument.showingMenu() || clicks.size()!=2) return false;
        }
        // Reopening an ordinary section should remember a locally browsed
        // page. Page keys must never masquerade as a section or patch edit.
        clicks.clear();
        if (!hit("Menu","Osc") || !hit("Menu","Page Next") || !instrument.lines()[0].endsWith("2/9") ||
            hit("Menu","Osc") || clicks!=std::vector<std::string_view>{"Osc","Single"}) return false;
        session.receive(CC{0xb0,6,2},0);
        sync();
        if (!instrument.lines()[0].endsWith("2/9") || clicks.size()!=2) return false;
        instrument.resetPages();
        instrument.closeDisplay();
        const auto realEdit=instrument.onEdit;
        std::vector<std::pair<int,int>> edits;
        instrument.onEdit=[&](int id,int value){edits.emplace_back(id,value);};
        clicks.clear();
        const int delayType=findParameter("delay_type");
        const auto originalBounds=getBounds();
        setSize(980,660);
        if (!testSoundPages() || !clicks.empty() ||
            edits!=std::vector<std::pair<int,int>>{{delayType,0},{delayType,2}}) return false;
        setBounds(originalBounds);
        edits.clear();
        instrument.resetPages();
        session.configure({},false,true,true,0);
        sync();
        if (!hit("Menu","FX Mod") || !hit("Menu","Page Previous") || !instrument.lines()[0].contains("FxSlot 1") ||
            !hit("Menu","Page Next") || !instrument.lines()[0].contains("FxSlot 2") ||
            !hit("Menu","Page Previous") || !instrument.lines()[0].contains("FxSlot 1")) return false;
        const int fxId=findParameter("fx_mod_matrix_selection");
        if (edits!=std::vector<std::pair<int,int>>{{fxId,1},{fxId,0}}) return false;
        for (auto cc:{CC{0xb0,99,25},CC{0xb0,98,8},CC{0xb0,6,3}}) session.receive(cc,0);
        sync();
        if (!instrument.lines()[0].contains("FxSlot 4") || edits.size()!=2) return false;
        show(5);
        auto* selectedSlot=dynamic_cast<ComboBox*>(modMap.findChildWithID("slot"));
        if (!selectedSlot || selectedSlot->getSelectedId()!=20) return false;
        modMap.inspect(17);
        if (page!=0 || !instrument.lines()[0].contains("FxSlot 2") || edits.size()!=3 ||
            edits.back()!=std::pair{fxId,1}) return false;
        const int mainId=findParameter("mod_matrix_selection");
        show(5);
        if (selectedSlot->getSelectedId()!=18 || !setChoice("slot",14) || page!=5 || !instrument.lines()[0].contains("Slot 15") ||
            edits.size()!=4 || edits.back()!=std::pair{mainId,14}) return false;
        show(4);
        clicks.clear();
        for (int i=0;i<20;++i) {
            const auto* field=matrixFields()[i][depthColumn];
            menus.onSelect(*field);
            if (edits.size()!=size_t(5+i) || edits.back()!=std::pair{i<16 ? mainId : fxId,i%16} ||
                instrument.selectedField()!=field) return false;
            if (!menus.select(*field) || edits.size()!=size_t(5+i)) return false;
        }
        for (auto& field:menuFields)
            if (field.menu=="Osc" && field.field=="KeySync") menus.onSelect(field);
        if (clicks!=std::vector<std::string_view>{"Osc"} || !instrument.lines()[0].endsWith("2/9")) return false;
        instrument.resetPages();
        instrument.closeDisplay();
        show(0);
        instrument.onEdit=realEdit;
        instrument.onScreenButton=real;
        const auto realMode=instrument.onMode;
        std::vector<CC> requests;
        instrument.onMode=[&](bool multi) {
            submitMode(multi,[&](CC cc){requests.push_back(cc);return true;});
        };
        session.enable(true);
        hit("Master","Multi");
        if (!session.routing.multi || mode.getSelectedId()!=2 || requests.size()!=3 ||
            requests.back()!=CC{0xb0,6,1}) return false;
        target.setSelectedId(2,sendNotificationSync);
        hit("Master","Single");
        if (session.routing.multi || mode.getSelectedId()!=1 || requests.size()!=6 ||
            requests.back()!=CC{0xb2,6,0}) return false;
        hit("Master","Single");
        if (requests.size()!=9 || requests.back()!=CC{0xb1,6,0}) return false;
        session.configure({true,1,1,1},false,true,true,0);
        session.enable(true);
        sync();
        hit("Master","Single");
        if (!session.routing.multi || mode.getSelectedId()!=2 || requests.size()!=9 || !readChannels.isVisible()) return false;
        if (!session.requestChannels()) return false;
        session.tick(1,{}, {}, [](BufferMode mode){return mode==BufferMode::settings;});
        Bytes channels(527); // Synthetic 1/1/1 settings reply. No physical MIDI.
        constexpr Byte settingsHeader[]{0xf0,0,0x20,0x29,1,0x11,1,0x33,4};
        std::copy(std::begin(settingsHeader),std::end(settingsHeader),channels.begin());
        channels.back()=0xf7;
        session.receive(channels,2);
        noticeUntil=0;
        sync();
        if (!channelSummary().contains("Summit reported") || !connectionReport().contains("Overlapping channels") ||
            global.getSelectedId()!=1 || chA.getSelectedId()!=1 || chB.getSelectedId()!=1) return false;
        // A shared-channel Page press can follow a menu press in the same timer tick.
        for (auto cc:{CC{0xb0,99,62},CC{0xb0,98,0},CC{0xb0,6,9},
                      CC{0xb0,99,25},CC{0xb0,98,8},CC{0xb0,6,2}}) session.receive(cc,3);
        sync();
        if (!instrument.lines()[0].contains("FxSlot 3") || !connectionReport().contains("shared Multi page")) return false;
        show(5);
        if (selectedSlot->getSelectedId()!=19) return false;
        show(3);
        if (!copyStatus.isVisible() || copyStatus.getBounds().intersects(readChannels.getBounds())) return false;
        const auto oldBounds=getBounds();
        setSize(980,660);
        {
            FileOutputStream out(directory.getChildFile("shared-settings.png"));
            if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed() ||
                !PNGImageFormat().writeImageToStream(createComponentSnapshot(getLocalBounds()),out)) return false;
        }
        setBounds(oldBounds);
        // Only the physical channel dials change the hardware settings.
        for (auto cc:{CC{0xb0,99,64},CC{0xb0,98,41},CC{0xb0,6,1},CC{0xb0,120,0},
                      CC{0xb0,99,64},CC{0xb0,98,42},CC{0xb0,6,1},CC{0xb0,120,0},
                      CC{0xb0,99,64},CC{0xb0,98,42},CC{0xb0,6,2},CC{0xb1,120,0}}) session.receive(cc,4);
        show(0);
        if (readChannels.isVisible() || !session.armed || !session.routing.distinct() ||
            chA.getSelectedId()!=2 || chB.getSelectedId()!=3 || global.getSelectedId()!=1) return false;
        hit("Master","Single");
        if (session.routing.multi || requests.size()!=12 || requests.back()!=CC{0xb2,6,0}) return false;
        instrument.onMode=realMode;
        session.configure({},false,true,true,0);
        sync();
        instrument.closeDisplay();
        session.receive(CC{0xb0,99,64},0);
        session.receive(CC{0xb0,98,42},0);
        session.receive(CC{0xb0,6,3},0);
        sync();
        if (!instrument.lines()[0].endsWith("4/33") || !instrument.lines()[2].contains("PartB Chan") ||
            chB.getSelectedId()!=4 || !instrument.lines()[2].endsWith(">")) return false;
        session.receive(CC{0xb0,6,2},0);
        sync();
        instrument.closeDisplay();
    }
    session.receive(CC{0xb0,32,1},0);
    session.receive(ProgramChange{0xc0,8},0);
    sync();
    if (patchTitle.getText()!="Little Grey Bass" || !programs.getText().contains("Little Grey Bass")) return false;
    session.receive(CC{0xb0,32,3},1);
    session.receive(ProgramChange{0xc0,17},2);
    sync();
    if (patchTitle.getText()!="Spacejazz Ranger" || destination()!=PatchSlot{3,17}) return false;
    patchTitle.setText("Custom patch",sendNotificationSync);
    session.receive(ProgramChange{0xc0,18},3);
    sync();
    if (patchText()!="Program 018" || !currentName().isEmpty()) return false;
    session.receive(CC{0xb0,32,3},4);
    session.receive(ProgramChange{0xc0,17},5);
    sync();
    if (patchTitle.getText()!="Custom patch" || devices.inputOpen() || devices.outputOpen()) return false;
    setSize(980,660);
    session.enablePatches(true);
    sync();
    noticeUntil=0;
    for (auto* button:{&patch,&backPatch,&loadPatch,&readPatch,&lockPatches,&importFile})
        if (getComponentAt(button->getBounds().getCentre())!=button) return false;
    auto checkImage=[&](String file) {
        auto image=createComponentSnapshot(getLocalBounds());
        FileOutputStream out(directory.getChildFile(file+".png"));
        return out.openedOk() && out.setPosition(0) && out.truncate().wasOk() && PNGImageFormat().writeImageToStream(image,out);
    };
    if (!checkImage("usb-simulated")) return false;
    session.receive(Bytes{0x90,51,112},6);
    session.receive(Bytes{0x90,54,78},6);
    sync();
    if (instrument.activeLights()!=std::array{2,0}) return false;
    session.receive(CC{0xb0,123,0},7);
    sync();
    if (instrument.activeLights()!=std::array{0,0}) return false;
    if (confirmPatch(PatchAction::step) || !confirmPatch(PatchAction::load)) return false;
    loadConfirmed=true;
    session.enable(true);
    if (!session.edit(Part::single,findParameter("filter_resonance"),47,7) ||
        confirmPatch(PatchAction::step) || !confirmPatch(PatchAction::load)) return false;
    lockPatches.onClick();
    if (patch.isEnabled() || backPatch.isEnabled() || loadPatch.isEnabled() || !lockPatches.isVisible()) return false;
    instrument.onPatch(1);
    if (session.patchPending() || !notice.contains("locked")) return false;
    instrument.onInitialise();
    if (session.patchPending() || !notice.contains("locked")) return false;
    lockPatches.onClick();
    if (!patch.isEnabled() || !backPatch.isEnabled() || !loadPatch.isEnabled() || loadConfirmed ||
        confirmPatch(PatchAction::step)) return false;
    session.enable(false);
    noticeUntil=0;
    show(3);
    if (!fullScalePads.isVisible() || fullScalePads.getBounds().intersects(arm.getBounds()) ||
        !fullScalePads.getToggleState() || !session.fullScalePads) return false;
    if (!sendMode.isVisible() || mode.getBounds().intersects(sendMode.getBounds()) ||
        !chA.isEnabled() || !chB.isEnabled() || sendMode.getButtonText()!="Send Single") return false;
    if (!autoRead.isVisible() || !fetchNames.isVisible() || !body.contains(fetchNames.getBounds())
        || !checkImage("usb-settings")) return false;
    show(0);
    // Hardware-style session with a fake read callback. No real endpoints are open.
    session.enableAutoRead(true,10);
    int reads=0;
    auto tick=[&](TimeMs now) {
        session.tick(now,{},{},[&](BufferMode buffer){ ++reads; return (buffer==BufferMode::multi)==session.routing.multi; });
        sync();
    };
    tick(220);
    if (reads!=1 || readPatch.getButtonText()!="Reading...") return false;
    tick(2300);
    if (readPatch.getButtonText()!="Retry read" || !checkImage("usb-timeout")) return false;
    const auto multiPath=SystemStats::getEnvironmentVariable("SUMMIT_TEST_MULTI",{});
    if (multiPath.isNotEmpty()) {
        MemoryBlock file;
        if (!File(multiPath).loadFileAsData(file) || file.getSize()!=MultiPatch::size) return false;
        auto bytes=std::span<const Byte>(static_cast<const Byte*>(file.getData()),file.getSize());
        session.enable(true);
        if (!session.switchMode(Part::single,true,2400,[](CC){return true;})) return false;
        session.receive(CC{0xb0,32,2},2409);
        session.receive(ProgramChange{0xc0,8},2410);
        session.receive(ProgramChange{0xc1,0},2411);
        session.receive(ProgramChange{0xc2,0},2412);
        tick(2600);
        session.receive(bytes,2610);
        if (reads!=2 || !session.hasCurrent() || !session.activeMulti()) return false;
        sync();
        if (!instrument.lines()[2].contains("MultiPatch 008") || !instrument.lines()[3].contains("MultiBank  B")) return false;
        if (destination()!=PatchSlot{2,8} || !target.isVisible() || mode.getSelectedId()!=2 ||
            sendMode.getButtonText()!="Send Multi" || !programs.getText().contains(str(session.activeMulti()->name))) return false;
        setSize(1560,794);
        for (const auto side:{Part::a,Part::b}) {
            target.setSelectedId(side==Part::a ? 1 : 2,sendNotificationSync);
            sync();
            const auto& partNames=session.activeMulti()->partNames;
            if (part!=side || patchTitle.getText()!=str(session.activeMulti()->name) ||
                !target.getTooltip().contains(str(partNames[side==Part::b]))) return false;
            if (partNames[0]==partNames[1] && !target.getText().contains("Ch "+String(session.routing.channel(side)))) return false;
            for (const auto& control:controls) {
                if (registry[control->id].id=="local_master") continue;
                auto v=session.get(side,session.knobTarget(side,control->id)).value();
                if (!v || !control->getTooltip().contains(valueText(registry[session.knobTarget(part,control->id)],v))) return false;
            }
            if (!checkImage(side==Part::a ? "private-part-a" : "private-part-b")) return false;
        }
        if (!hit("Menu","Save") || !exportSound.isVisible() || !exportSound.isEnabled() ||
            !session.receivedPatch() || !std::ranges::equal(*session.receivedPatch(),bytes)) return false;
        if (!session.importMulti(bytes) || session.receivedPatch()) return false;
        sync();
        if (!session.previewing() || linkFile.isVisible() || !importFile.isVisible()) return false;
    }
    session.configure({},false,true,true,2400);
    part=Part::single;
    reads=0;
    sync();
    if (target.isVisible() || target.getItemText(0)!="Part A" || target.getItemText(1)!="Part B") return false;
    const auto path=SystemStats::getEnvironmentVariable("SUMMIT_TEST_SINGLE",{});
    if (path.isEmpty()) return true;
    MemoryBlock data;
    if (!File(path).loadFileAsData(data) || data.getSize()!=SinglePatch::size) return false;
    auto bytes=std::span<const Byte>(static_cast<const Byte*>(data.getData()),data.getSize());
    const auto decoded=SinglePatch::parse(bytes);
    if (!decoded || session.importSingles(bytes)!=1) return false;
    sync();
    if (!decoded->slot) {
        if (!linkFile.isVisible() || patchTitle.getText()!=str(decoded->name)) return false;
        bank.setSelectedId(1,sendNotificationSync);
        programs.setSelectedId(1,sendNotificationSync);
        linkFile.onClick();
    }
    const auto address=decoded->slot.value_or(PatchSlot{1,0});
    session.receive(CC{0xb0,32,Byte(address.bank)},6);
    session.receive(ProgramChange{0xc0,Byte(address.number)},7);
    sync();
    if (!session.activeSingle() || patchTitle.getText()!=str(decoded->name)) return false;
    // Repeat without the imported file or linked slot. Deliver it as the reply to a program change.
    if (!decoded->slot) {
        session.configure({},false,true,true,2500);
        session.enableAutoRead(true,2500);
        session.receive(CC{0xb0,32,1},2510);
        session.receive(ProgramChange{0xc0,8},2511);
        tick(2720);
        if (reads!=1 || session.activeSingle() || !session.readPending()) return false;
        session.receive(bytes,2730);
        sync();
        if (!session.hasCurrent() || session.readPending() || patchTitle.getText()!=str(decoded->name)
            || !programs.getText().contains(str(decoded->name)) || devices.inputOpen() || devices.outputOpen()) return false;
        for (const auto& control:controls) {
            if (registry[control->id].id=="local_master") continue;
            const auto& state=session.get(part,session.knobTarget(part,control->id));
            if (!state.fromPatch() || !control->getTooltip().contains(valueText(registry[session.knobTarget(part,control->id)],state.value()))) return false;
        }
    }
    // Keep fixture images in the ignored local test directory.
    setSize(1560,794);
    noticeUntil=0;
    if (!checkImage("private-panel")) return false;
    show(0);
    if (!showingShapes() || !checkImage("private-shapes")) return false;
    show(0);
    instrument.openMenu("Osc");
    sync();
    if (!checkImage("private-oled")) return false;
    show(5);
    if (!checkImage("private-map")) return false;
    show(4);
    menus.open("Osc");
    if (!checkImage("private-osc")) return false;
    menus.open("Mod");
    return checkImage("private-mod");
}
} // namespace

std::unique_ptr<juce::Component> createStudio() { return std::make_unique<Studio>(); }
bool renderSmokeTest(const juce::File& path) { return std::make_unique<Studio>(true)->smoke(path); }
} // namespace summit
