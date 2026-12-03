#ifndef ANT_PROJECT_UI_RENDERER_HPP
#define ANT_PROJECT_UI_RENDERER_HPP

#include <iostream>
#include <ostream>

class IViewer {
public:
    virtual ~IViewer() = default;
    virtual void render(int currentHour, int population) = 0;
    virtual bool isOpen() const = 0;
};

class ConsoleViewer : public IViewer {
public:
    explicit ConsoleViewer(int renderEveryNHours = 24, std::ostream& out = std::cout);

    void render(int currentHour, int population) override;
    bool isOpen() const override;

private:
    int renderEveryNHours_;
    std::ostream& out_;
    bool open_;
};

#endif // ANT_PROJECT_UI_RENDERER_HPP