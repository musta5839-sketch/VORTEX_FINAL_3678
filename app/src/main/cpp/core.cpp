cpp
#include <vector>
#include <array>
#include <random>
#include <algorithm>
#include <functional>
#include <memory>

struct Vector2 {
    int x, y;
    Vector2(int x = 0, int y = 0) : x(x), y(y) {}
    
    bool operator==(const Vector2& other) const {
        return x == other.x && y == other.y;
    }
    
    Vector2 operator+(const Vector2& other) const {
        return {x + other.x, y + other.y};
    }
};

enum class TileType {
    Empty,
    Red,
    Blue,
    Green,
    Yellow,
    Purple,
    Bomb,
    Rocket,
    Count
};

struct Tile {
    TileType type = TileType::Empty;
    bool isSelected = false;
    bool isMatched = false;
    int matchGroup = -1;
    
    bool isEmpty() const { return type == TileType::Empty; }
    bool isSpecial() const { return type == TileType::Bomb || type == TileType::Rocket; }
};

class PuzzleGame {
private:
    static const int BOARD_WIDTH = 8;
    static const int BOARD_HEIGHT = 8;
    
    std::array<std::array<Tile, BOARD_WIDTH>, BOARD_HEIGHT> board;
    int score = 0;
    int movesRemaining = 25;
    int targetScore = 1000;
    
    Vector2 selectedTile = {-1, -1};
    Vector2 swapTile = {-1, -1};
    
    enum class GameState {
        Idle,
        Swapping,
        Matching,
        Falling,
        GameOver,
        Victory
    };
    
    GameState currentState = GameState::Idle;
    float stateTimer = 0.0f;
    
    std::mt19937 rng;
    std::uniform_int_distribution<int> tileDist;
    
    std::vector<Vector2> specialEffectsToProcess;
    
    struct MatchGroup {
        std::vector<Vector2> tiles;
        bool horizontal = false;
        bool vertical = false;
        int size() const { return tiles.size(); }
    };
    
    std::vector<MatchGroup> currentMatches;
    
public:
    PuzzleGame() : rng(std::random_device{}()), 
                   tileDist(static_cast<int>(TileType::Red), 
                           static_cast<int>(TileType::Purple)) {
        initializeBoard();
    }
    
    void initializeBoard() {
        score = 0;
        movesRemaining = 25;
        currentState = GameState::Idle;
        selectedTile = {-1, -1};
        currentMatches.clear();
        specialEffectsToProcess.clear();
        
        // Fill board with random tiles
        for (int y = 0; y < BOARD_HEIGHT; y++) {
            for (int x = 0; x < BOARD_WIDTH; x++) {
                board[y][x] = {static_cast<TileType>(tileDist(rng)), false, false};
            }
        }
        
        // Remove initial matches
        while (findMatches()) {
            removeMatches();
            fillEmptySpaces();
        }
    }
    
    void update(float dt) {
        switch (currentState) {
            case GameState::Idle:
                break;
                
            case GameState::Swapping:
                stateTimer += dt;
                if (stateTimer >= 0.3f) {
                    performSwap();
                    currentState = GameState::Matching;
                    stateTimer = 0.0f;
                }
                break;
                
            case GameState::Matching:
                stateTimer += dt;
                if (stateTimer >= 0.2f) {
                    if (findMatches()) {
                        processMatches();
                        currentState = GameState::Falling;
                    } else {
                        // No matches found, swap back
                        performSwap(); // Swap back
                        currentState = GameState::Idle;
                        selectedTile = {-1, -1};
                    }
                    stateTimer = 0.0f;
                }
                break;
                
            case GameState::Falling:
                stateTimer += dt;
                if (stateTimer >= 0.4f) {
                    applyGravity();
                    fillEmptySpaces();
                    
                    if (findMatches()) {
                        currentState = GameState::Matching;
                    } else {
                        currentState = GameState::Idle;
                        selectedTile = {-1, -1};
                        
                        if (score >= targetScore) {
                            currentState = GameState::Victory;
                        } else if (movesRemaining <= 0) {
                            currentState = GameState::GameOver;
                        }
                    }
                    stateTimer = 0.0f;
                }
                break;
                
            case GameState::GameOver:
            case GameState::Victory:
                break;
        }
    }
    
    bool selectTile(int x, int y) {
        if (currentState != GameState::Idle) return false;
        if (!isValidPosition(x, y)) return false;
        
        Vector2 pos(x, y);
        
        if (selectedTile.x == -1) {
            // First selection
            selectedTile = pos;
            board[y][x].isSelected = true;
            return true;
        } else {
            // Second selection
            if (pos == selectedTile) {
                // Deselect
                board[selectedTile.y][selectedTile.x].isSelected = false;
                selectedTile = {-1, -1};
                return true;
            }
            
            // Check if adjacent
            if (isAdjacent(selectedTile, pos)) {
                swapTile = pos;
                currentState = GameState::Swapping;
                stateTimer = 0.0f;
                return true;
            } else {
                // Select new tile
                board[selectedTile.y][selectedTile.x].isSelected = false;
                selectedTile = pos;
                board[y][x].isSelected = true;
                return true;
            }
        }
    }
    
    int getScore() const { return score; }
    int getMovesRemaining() const { return movesRemaining; }
    int getTargetScore() const { return targetScore; }
    GameState getState() const { return currentState; }
    
    const Tile& getTile(int x, int y) const {
        static Tile emptyTile;
        if (isValidPosition(x, y)) {
            return board[y][x];
        }
        return emptyTile;
    }
    
private:
    bool isValidPosition(int x, int y) const {
        return x >= 0 && x < BOARD_WIDTH && y >= 0 && y < BOARD_HEIGHT;
    }
    
    bool isAdjacent(const Vector2& a, const Vector2& b) const {
        int dx = std::abs(a.x - b.x);
        int dy = std::abs(a.y - b.y);
        return (dx == 1 && dy == 0) || (dx == 0 && dy == 1);
    }
    
    void performSwap() {
        if (!isValidPosition(selectedTile.x, selectedTile.y) ||
            !isValidPosition(swapTile.x, swapTile.y)) {
            return;
        }
        
        std::swap(board[selectedTile.y][selectedTile.x],
                  board[swapTile.y][swapTile.x]);
        
        // Clear selection
        board[selectedTile.y][selectedTile.x].isSelected = false;
        board[swapTile.y][swapTile.x].isSelected = false;
        
        movesRemaining--;
    }
    
    bool findMatches() {
        currentMatches.clear();
        
        // Check horizontal matches
        for (int y = 0; y < BOARD_HEIGHT; y++) {
            for (int x = 0; x < BOARD_WIDTH - 2; x++) {
                TileType type = board[y][x].type;
                if (type == TileType::Empty || board[y][x].isSpecial()) continue;
                
                if (board[y][x + 1].type == type && 
                    board[y][x + 2].type == type) {
                    
                    MatchGroup group;
                    group.horizontal = true;
                    group.tiles.push_back({x, y});
                    group.tiles.push_back({x + 1, y});
                    group.tiles.push_back({x + 2, y});
                    
                    // Extend match
                    for (int i = x + 3; i < BOARD_WIDTH; i++) {
                        if (board[y][i].type == type) {
                            group.tiles.push_back({i, y});
                        } else {
                            break;
                        }
                    }
                    
                    currentMatches.push_back(group);
                    x += group.size() - 1;
                }
            }
        }
        
        // Check vertical matches
        for (int x = 0; x < BOARD_WIDTH; x++) {
            for (int y = 0; y < BOARD_HEIGHT - 2; y++) {
                TileType type = board[y][x].type;
                if (type == TileType::Empty || board[y][x].isSpecial()) continue;
                
                if (board[y + 1][x].type == type && 
                    board[y + 2][x].type == type) {
                    
                    MatchGroup group;
                    group.vertical = true;
                    group.tiles.push_back({x, y});
                    group.tiles.push_back({x, y + 1});
                    group.tiles.push_back({x, y + 2});
                    
                    // Extend match
                    for (int i = y + 3; i < BOARD_HEIGHT; i++) {
                        if (board[i][x].type == type) {
                            group.tiles.push_back({x, i});
                        } else {
                            break;
                        }
                    }
                    
                    currentMatches.push_back(group);
                    y += group.size() - 1;
                }
            }
        }
        
        return !currentMatches.empty();
    }
    
    void processMatches() {
        int matchCount = 0;
        
        for (const auto& group : currentMatches) {
            matchCount += group.size();
            
            // Calculate score
            int baseScore = 100;
            int multiplier = 1;
            
            if (group.size() >= 4) {
                multiplier = 2;
                if (group.size() >= 5) {
                    multiplier = 3;
                }
            }
            
            score += baseScore * group.size() * multiplier;
            
            // Mark tiles as matched
            for (const auto& pos : group.tiles) {
                board[pos.y][pos.x].isMatched = true;
                
                // Check for special tile creation
                if (group.size() >= 4) {
                    specialEffectsToProcess.push_back(pos);
                }
            }
        }
        
        // Remove matched tiles
        removeMatches();
        
        // Process special effects
        processSpecialEffects();
    }
    
    void removeMatches() {
        for (int y = 0; y < BOARD_HEIGHT; y++) {
            for (int x = 0; x < BOARD_WIDTH; x++) {
                if (board[y][x].isMatched) {
                    board[y][x] = {TileType::Empty, false, false};
                }
            }
        }
    }
    
    void applyGravity() {
        for (int x = 0; x < BOARD_WIDTH; x++) {
            int emptyCount = 0;
            
            for (int y = BOARD_HEIGHT - 1; y >= 0; y--) {
                if (board[y][x].isEmpty()) {
                    emptyCount++;
                } else if (emptyCount > 0) {
                    // Move tile down
                    board[y + emptyCount][x] = board[y][x];
                    board[y][x] = {TileType::Empty, false, false};
                }
            }
        }
    }
    
    void fillEmptySpaces() {
        for (int y = 0; y < BOARD_HEIGHT; y++) {
            for (int x = 0; x < BOARD_WIDTH; x++) {
                if (board[y][x].isEmpty()) {
                    board[y][x] = {static_cast<TileType>(tileDist(rng)), false, false};
                }
            }
        }
    }
    
    void processSpecialEffects() {
        for (const auto& pos : specialEffectsToProcess) {
            // For simplicity, create a bomb at the position
            board[pos.y][pos.x].type = TileType::Bomb;
        }
        specialEffectsToProcess.clear();
    }
    
    void activateBomb(const Vector2& pos) {
        // Remove tiles in 3x3 area around bomb
        for (int dy = -1; dy <= 1; dy++) {
            for (int dx = -1; dx <= 1; dx++) {
                int x = pos.x + dx;
                int y = pos.y + dy;
                
                if (isValidPosition(x, y)) {
                    if (!board[y][x].isEmpty()) {
                        score += 50;
                        board[y][x] = {TileType::Empty, false, false};
                    }
                }
            }
        }
    }
    
    void activateRocket(const Vector2& pos, bool horizontal) {
        if (horizontal) {
            // Remove entire row
            for (int x = 0; x < BOARD_WIDTH; x++) {
                if (!board[pos.y][x].isEmpty()) {
                    score += 50;
                    board[pos.y][x] = {TileType::Empty, false, false};
                }
            }
        } else {
            // Remove entire column
            for (int y = 0; y < BOARD_HEIGHT; y++) {
                if (!board[y][pos.x].isEmpty()) {
                    score += 50;
                    board[y][pos.x] = {TileType::Empty, false, false};
                }
            }
        }
    }
};
