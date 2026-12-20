#pragma once

#include "ofxOceanodeNodeModel.h"
#include <cfloat>
#include <climits>
#include <utility>

class pathSplitter : public ofxOceanodeNodeModel {
public:
    pathSplitter() : ofxOceanodeNodeModel("Path Splitter") {}

    void setup() override {
        description = "Outputs only the selected paths of an XY shape whose paths are separated "
            "by -1. Index lists the paths to keep, counted from 0 in input order: {0,2} outputs "
            "paths 0 and 2 separated by -1, in the order listed (repeats are allowed). {-1} "
            "outputs nothing. Negative or out-of-range indexes are ignored. Calculation is "
            "triggered by X and by Index: send Y first. Unequal XY sizes retain the last outputs.";
        addParameter(xIn.set("X", {0.5f}, {-FLT_MAX}, {FLT_MAX}));
        addParameter(yIn.set("Y", {0.5f}, {-FLT_MAX}, {FLT_MAX}));
        addParameter(index.set("Index", {0}, {-1}, {INT_MAX}));
        addSeparator("Outputs", ofColor(100));
        addOutputParameter(xOut.set("Out.X", {0.5f}, {-FLT_MAX}, {FLT_MAX}));
        addOutputParameter(yOut.set("Out.Y", {0.5f}, {-FLT_MAX}, {FLT_MAX}));

        listeners.push(xIn.newListener([this](std::vector<float>&) { calculate(); }));
        listeners.push(index.newListener([this](std::vector<int>&) { calculate(); }));
    }

private:
    void calculate() {
        const std::vector<float>& x = xIn.get();
        const std::vector<float>& y = yIn.get();
        if(x.size() != y.size()) return;

        // Locate each path as a [begin, end) range of points between separators.
        ranges.clear();
        const size_t n = x.size();
        size_t begin = 0;
        for(size_t i = 0; i <= n; i++) {
            if(i == n || x[i] == -1 || y[i] == -1) {
                if(i > begin) ranges.emplace_back(begin, i);
                begin = i + 1;
            }
        }

        bufferX.clear();
        bufferY.clear();
        for(int idx : index.get()) {
            if(idx < 0 || static_cast<size_t>(idx) >= ranges.size()) continue;
            if(!bufferX.empty()) {
                bufferX.push_back(-1);
                bufferY.push_back(-1);
            }
            const auto& r = ranges[idx];
            bufferX.insert(bufferX.end(), x.begin() + r.first, x.begin() + r.second);
            bufferY.insert(bufferY.end(), y.begin() + r.first, y.begin() + r.second);
        }

        // Stage both before either callback, then trigger X-driven consumers last.
        xOut.setWithoutEventNotifications(bufferX);
        yOut.setWithoutEventNotifications(bufferY);
        yOut.set(bufferY);
        xOut.set(bufferX);
    }

    ofParameter<std::vector<float>> xIn, yIn, xOut, yOut;
    ofParameter<std::vector<int>> index;
    std::vector<std::pair<size_t, size_t>> ranges;
    std::vector<float> bufferX, bufferY;
    ofEventListeners listeners;
};
