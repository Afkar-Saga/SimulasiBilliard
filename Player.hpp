#ifndef PLAYER_HPP
#define PLAYER_HPP

#include <string>

enum class BallGroup {
    None, 
    Solid,  
    Striped  
};

class Player {
private:
    int id;
    std::string name;
    BallGroup group;
    int pocketedCount;  
public:
    static const int GroupSize = 7; 

    Player();
    Player(int playerId, const std::string& playerName);

    void reset();           
    void setGroup(BallGroup newGroup);
    void addPocketed();

    int getId() const;
    const std::string& getName() const;
    BallGroup getGroup() const;
    bool hasGroup() const;
    int getPocketedCount() const;
    int getRemainingCount() const;
    bool hasClearedGroup() const; 
};

#endif
