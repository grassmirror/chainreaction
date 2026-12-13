#pragma once

#include "ChainEngine.h"
#include <JuceHeader.h>

class PatchGraphComponent : public juce::Component,
                            public juce::FileDragAndDropTarget,
                            private juce::Timer
{
public:
    explicit PatchGraphComponent (ChainEngine& engine);
    ~PatchGraphComponent() override = default;

    void paint (juce::Graphics& g) override;
    void resized() override {}
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;
    bool keyPressed (const juce::KeyPress& key) override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray& files, int x, int y) override;
    void fileDragMove (const juce::StringArray& files, int x, int y) override;
    void fileDragExit (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

    void selectNode (const juce::String& id) { selectedNode = id; selectedWire = {}; repaint(); }
    void clearSelection() { selectedNode = {}; selectedWire = {}; repaint(); }

    /** First free spot on the canvas (graph coordinates) for a new module. */
    juce::Point<float> findFreeSpot() const;

    std::function<void (const DrumNode&)> onNodeSelected;
    std::function<void (const Wire&)> onWireSelected;
    std::function<void()> onPatchChanged;

private:
    void timerCallback() override;
    void showCanvasMenu (juce::Point<float> pos);
    void keepNodesInside();
    /** Modules sitting on top of each other (e.g. sequencer-only presets) get laid out in a ring. */
    void spreadStackedNodes();
    juce::Rectangle<float> nodeBounds (const DrumNode& n) const;
    struct Chip
    {
        juce::Rectangle<float> area;
        juce::String text;
        bool selected = false;
        bool locked = false;
        juce::String wireId;
    };
    std::vector<Chip> lastChips;
    /** Draws the wire and queues its label chip, nudged along the wire clear of chips already placed. */
    void drawWire (juce::Graphics& g, const Wire& w, const DrumNode* a, const DrumNode* b, bool selected, bool twoWay,
                   std::vector<Chip>& chips);
    juce::Line<float> wireLine (const DrumNode& a, const DrumNode& b, bool twoWay) const;
    static bool isTwoWay (const Wire& w, const std::vector<Wire>& wires);
    juce::String hitNodeId (juce::Point<float> p) const;

    ChainEngine& engine;
    juce::String selectedNode;
    juce::String selectedWire;
    juce::String dragNode;
    juce::String wireFrom;
    juce::Point<float> wireDragPos;
    bool wiring = false;
    juce::StringArray flashIds;
    juce::String dropHoverNode;
    juce::Point<float> dropPos;
    bool draggingFiles = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PatchGraphComponent)
};
