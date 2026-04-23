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

class LinearScanRegisterAllocator {
private:
    int regNum;
    std::vector<int> freeRegs;
    std::vector<LiveInterval*> active;
    
    void expireOldIntervals(LiveInterval& i) {
        std::vector<LiveInterval*> newActive;
        for (LiveInterval* interval : active) {
            if (interval->endpoint >= i.startpoint) {
                newActive.push_back(interval);
            } else {
                freeRegs.push_back(interval->location->getId());
            }
        }
        active = newActive;
    }
    
    void spillAtInterval(LiveInterval& i) {
        LiveInterval* spill = &i;
        
        for (LiveInterval* interval : active) {
            if (interval->endpoint > spill->endpoint) {
                spill = interval;
            }
        }
        
        if (spill == &i) {
            i.location = new StackSlot();
        } else {
            i.location = spill->location;
            spill->location = new StackSlot();
            
            std::vector<LiveInterval*> newActive;
            for (LiveInterval* interval : active) {
                if (interval != spill) {
                    newActive.push_back(interval);
                }
            }
            newActive.push_back(&i);
            
            std::vector<LiveInterval*> sortedActive;
            while (!newActive.empty()) {
                LiveInterval* minInterval = newActive[0];
                int minIdx = 0;
                for (int j = 1; j < newActive.size(); j++) {
                    if (newActive[j]->endpoint < minInterval->endpoint) {
                        minInterval = newActive[j];
                        minIdx = j;
                    }
                }
                sortedActive.push_back(minInterval);
                newActive.erase(newActive.begin() + minIdx);
            }
            active = sortedActive;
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
                active.push_back(&interval);
                
                std::vector<LiveInterval*> sortedActive;
                std::vector<LiveInterval*> temp = active;
                while (!temp.empty()) {
                    LiveInterval* minInterval = temp[0];
                    int minIdx = 0;
                    for (int j = 1; j < temp.size(); j++) {
                        if (temp[j]->endpoint < minInterval->endpoint) {
                            minInterval = temp[j];
                            minIdx = j;
                        }
                    }
                    sortedActive.push_back(minInterval);
                    temp.erase(temp.begin() + minIdx);
                }
                active = sortedActive;
            } else {
                spillAtInterval(interval);
            }
        }
    }
};

#endif
