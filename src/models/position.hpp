#ifndef MODELS_POSITION_HPP
#define MODELS_POSITION_HPP

class Position
{
private:
    int x;
    int y;

public:
    Position();
    Position(int x, int y);

    int getX() const;
    int getY() const;
    void setX(int x);
    void setY(int y);

    bool operator==(const Position& other) const;
};

#endif
