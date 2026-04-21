#pragma once

#include <exception>
#include <optional>

class InvalidOperation : public std::exception {
public:
    const char* what() const noexcept override { return "invalid operation"; }
};

struct PlayInfo {
    int dummyCount = 0;
    int magnifierCount = 0;
    int converterCount = 0;
    int cageCount = 0;
};

class GameState {
public:
    enum class BulletType { Live, Blank };
    enum class ItemType { Dummy, Magnifier, Converter, Cage };

    GameState()
        : currentPlayer_(0), liveCount_(0), blankCount_(0),
          usedCageThisTurn_(false), activeCageEffect_(false) {
        hp_[0] = 5;
        hp_[1] = 5;
    }

    // Operations
    void fireAtOpponent(BulletType topBulletBeforeAction) {
        if (topBulletBeforeAction == BulletType::Live) {
            hp_[opponent()] -= 1;
        }
        consumeTopBullet(topBulletBeforeAction);
        handleEndOfTurnAfterShot();
    }

    void fireAtSelf(BulletType topBulletBeforeAction) {
        bool endsTurn = false;
        if (topBulletBeforeAction == BulletType::Live) {
            hp_[currentPlayer_] -= 1;
            endsTurn = true;
        }
        consumeTopBullet(topBulletBeforeAction);
        if (endsTurn) {
            handleEndOfTurnAfterShot();
        }
        // else continue turn
    }

    void useDummy(BulletType topBulletBeforeUse) {
        auto& info = items_[currentPlayer_];
        if (info.dummyCount <= 0) {
            throw InvalidOperation();
        }
        info.dummyCount -= 1;
        consumeTopBullet(topBulletBeforeUse);
        // Does not end turn
    }

    void useMagnifier(BulletType topBulletBeforeUse) {
        auto& info = items_[currentPlayer_];
        if (info.magnifierCount <= 0) {
            throw InvalidOperation();
        }
        info.magnifierCount -= 1;
        knownTop_ = topBulletBeforeUse;
        // Does not consume bullet, does not end turn
    }

    void useConverter(BulletType topBulletBeforeUse) {
        auto& info = items_[currentPlayer_];
        if (info.converterCount <= 0) {
            throw InvalidOperation();
        }
        info.converterCount -= 1;
        // Flip the top bullet type: adjust counts and lock the new known type
        if (topBulletBeforeUse == BulletType::Live) {
            --liveCount_;
            ++blankCount_;
            knownTop_ = BulletType::Blank;
        } else {
            --blankCount_;
            ++liveCount_;
            knownTop_ = BulletType::Live;
        }
    }

    void useCage() {
        auto& info = items_[currentPlayer_];
        if (info.cageCount <= 0) {
            throw InvalidOperation();
        }
        if (usedCageThisTurn_) {
            // At most once per turn even if multiple cages are held
            throw InvalidOperation();
        }
        info.cageCount -= 1;
        usedCageThisTurn_ = true;
        activeCageEffect_ = true;
    }

    // Supply
    void reloadBullets(int liveCount, int blankCount) {
        liveCount_ = liveCount;
        blankCount_ = blankCount;
        // New cylinder: the next bullet is unknown again
        knownTop_.reset();
    }

    void reloadItem(int playerId, ItemType item) {
        auto& info = items_[playerId];
        switch (item) {
            case ItemType::Dummy:     ++info.dummyCount; break;
            case ItemType::Magnifier: ++info.magnifierCount; break;
            case ItemType::Converter: ++info.converterCount; break;
            case ItemType::Cage:      ++info.cageCount; break;
        }
    }

    // Queries
    double nextLiveBulletProbability() const {
        if (knownTop_.has_value()) {
            return *knownTop_ == BulletType::Live ? 1.0 : 0.0;
        }
        int total = liveCount_ + blankCount_;
        if (total <= 0) return 0.0;
        return static_cast<double>(liveCount_) / static_cast<double>(total);
    }

    double nextBlankBulletProbability() const {
        if (knownTop_.has_value()) {
            return *knownTop_ == BulletType::Blank ? 1.0 : 0.0;
        }
        int total = liveCount_ + blankCount_;
        if (total <= 0) return 0.0;
        return static_cast<double>(blankCount_) / static_cast<double>(total);
    }

    // winner: -1 not finished; otherwise winner id (0/1)
    int winnerId() const {
        if (hp_[0] <= 0) return 1;
        if (hp_[1] <= 0) return 0;
        return -1;
    }

private:
    int opponent() const { return 1 - currentPlayer_; }

    void consumeTopBullet(BulletType t) {
        if (t == BulletType::Live) {
            --liveCount_;
        } else {
            --blankCount_;
        }
        // The identity of the next top bullet becomes unknown after consuming
        knownTop_.reset();
    }

    void handleEndOfTurnAfterShot() {
        if (activeCageEffect_) {
            // Cancel this end-of-turn once, effect is consumed
            activeCageEffect_ = false;
            // Stay on the same player, keep usedCageThisTurn_ = true to prevent re-use
        } else {
            // Switch to the other player: start of a new turn for them
            currentPlayer_ = opponent();
            usedCageThisTurn_ = false;
            activeCageEffect_ = false;
        }
    }

    // State
    int hp_[2];
    int currentPlayer_;

    int liveCount_;
    int blankCount_;

    std::optional<BulletType> knownTop_;

    PlayInfo items_[2];

    bool usedCageThisTurn_;
    bool activeCageEffect_;
};

