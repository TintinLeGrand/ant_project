#include "ui/renderer.hpp"
#include "../tests/fixtures/example_grid.hpp"

int main()
{
    Grid grid = makeExampleGrid();
#ifdef USE_SFML
    SfmlViewer viewer(grid.getWidth(), grid.getHeight(), 80);

    while (viewer.isOpen())
    {
        viewer.render(grid, 0);
    }

    return 0;
#endif
}
