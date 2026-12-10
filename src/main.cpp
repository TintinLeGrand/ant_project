#include <iostream>
#include <SFML/Graphics.hpp>

int main()
{
    std::cout << "hello world" << std::endl;
    sf::RenderWindow window(sf::VideoMode({800, 600}), "SFML window");
    const sf::Font font("resources/EncodeSansExpanded-Regular.ttf");
    sf::Text text(font, "hello world", 20);

    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            // Close window: exit
            if (event->is<sf::Event::Closed>())
                window.close();
        }
        window.clear();

        window.draw(text);
        window.display();
    }
}