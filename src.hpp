#ifndef LINEARSCAN_HPP
#define LINEARSCAN_HPP

#include <string>
#include <vector>
#include <set>

class Location {
public:
    virtual std::string show() const = 0;
    virtual int getId() const = 0;
};

class Register : public Location {
private:
    int id;
public:
    Register(int regId) : id(regId) {}
    
    virtual std::string show() const {
        return "reg" + std::to_string(id);
    }
    
    virtual int getId() const {
        return id;
    }
};

class StackSlot : public Location {
public:
    StackSlot() {}
    
    virtual std::string show() const {
        return "stack";
    }
    
    virtual int getId() const {
        return -1;
    }
};

struct LiveInterval {
    int startpoint;
    int endpoint;
    Location* location = nullptr;
};

struct IntervalCompare {
    bool operator()(const LiveInterval* a, const LiveInterval* b) const {
        if (a->endpoint != b->endpoint) {
            return a->endpoint < b->endpoint;
        }
        return a < b;
    }
};

class LinearScanRegisterAllocator {
private:
    int regNum;
    std::vector<int> freeRegs;
    std::set<LiveInterval*, IntervalCompare> active;
    
    void expireOldIntervals(LiveInterval& i) {
        std::vector<LiveInterval*> toRemove;
        for (LiveInterval* interval : active) {
            if (interval->endpoint >= i.startpoint) {
                break;
            }
            toRemove.push_back(interval);
            freeRegs.push_back(interval->location->getId());
        }
        for (LiveInterval* interval : toRemove) {
            active.erase(interval);
        }
    }
    
    void spillAtInterval(LiveInterval& i) {
        LiveInterval* spill = *active.rbegin();
        
        if (spill->endpoint > i.endpoint) {
            i.location = spill->location;
            spill->location = new StackSlot();
            active.erase(spill);
            active.insert(&i);
        } else {
            i.location = new StackSlot();
        }
    }
    
public:
    LinearScanRegisterAllocator(int regNum) : regNum(regNum) {
        for (int i = 0; i < regNum; i++) {
            freeRegs.push_back(i);
        }
    }
    
    void linearScanRegisterAllocate(std::vector<LiveInterval>& intervalList) {
        active.clear();
        freeRegs.clear();
        for (int i = regNum - 1; i >= 0; i--) {
            freeRegs.push_back(i);
        }
        
        for (int i = 0; i < intervalList.size(); i++) {
            LiveInterval& interval = intervalList[i];
            
            expireOldIntervals(interval);
            
            if (!freeRegs.empty()) {
                int reg = freeRegs.back();
                freeRegs.pop_back();
                interval.location = new Register(reg);
                active.insert(&interval);
            } else {
                spillAtInterval(interval);
            }
        }
    }
};

#endif
