#include <iostream>
#include <stdexcept>
#include "UiManager.h"

// Helper function to print results
void printElement(const char* name, int x, int y) 
{
    std::cout << "Element: " << name << " at (" << x << ", " << y << ")\n";
}


int main() 
{
    UiManager manager;

    //NOTE: each test is in a separate try catch so that all tests can be run even if one fails
    try
    {
        // Test addition
        std::cout << "Adding elements:\n";
        manager.Add("button_play", 100, 150);
        manager.Add("slider_volume", 200, 250);
        manager.Add("icon_settings", 300, 350);
        manager.Iterate(printElement);
    }
    catch(std::exception ex)
    {
        std::cerr << "Testing addition error: " << ex.what() << '\n';
    }
    
    try
    {
        // Test duplicate addition
        std::cout << "\nAdding duplicate 'button_play': " 
              << (manager.Add("button_play", 110, 160) ? "Success" : "Failed") 
              << "\n";
    }
    catch(std::exception ex)
    {
        std::cerr << "Test duplicate addition error: " << ex.what() << '\n';
    }
    
    int x, y;
    try
    {
        // Test retrieval
        std::cout << "\nRetrieving 'slider_volume': ";
        if (manager.Get("slider_volume", x, y))
        {
            std::cout << "Found at (" << x << ", " << y << ")\n";
        }   
        else
        {
            std::cout << "Not found\n";
        }
    }
    catch(std::exception ex)
    {
        std::cerr << "Test retrieval error: " << ex.what() << '\n';
    }

    try
    {
        // Test modification
        std::cout << "\nModifying 'icon_settings' to (400, 450): ";
        if (manager.Modify("icon_settings", 400, 450)) 
        {
            manager.Get("icon_settings", x, y);
            std::cout << "New position: (" << x << ", " << y << ")\n";
        } else 
        {
            std::cout << "Failed\n";
        }
    }
    catch(std::exception ex)
    {
        std::cerr << "Test modification error: " << ex.what() << '\n';
    }

    try
    {
        // Test deletion
        std::cout << "\nDeleting 'slider_volume': "
                << (manager.Remove("slider_volume") ? "Success" : "Failed") << "\n";
        std::cout << "Elements after deletion:\n";
        manager.Iterate(printElement);
    }
    catch(std::exception ex)
    {
        std::cerr << "Test deletion error: " << ex.what() << '\n';
    }

    try
    {
        // Test proximity search
        std::cout << "\nAdding more elements for proximity test:\n";
        manager.Add("button_stop", 100, 160);
        manager.Add("button_pause", 105, 155);
        manager.Add("slider_brightness", 400, 450);
        manager.Iterate(printElement);
        int results[manager._maxElements];
        int count = manager.ProximitySearch(100, 150, 10, results, manager._maxElements);
        std::cout << "\nProximity search near (100,150) with D=10. Found " << count << " elements:\n";
        for (int i = 0; i < count; ++i) 
        {
            int idx = results[i];
            std::cout << " - " << manager._elements.at(idx).Name.data() << " at ("
                    << manager._elements.at(idx).Location.X << ", " << manager._elements[idx].Location.Y << ")\n";
        }
    }
    catch(std::exception ex)
    {
        std::cerr << "Test proximity search error: " << ex.what() << '\n';
    }

    try
    {
        // Test non-existent element
        std::cout << "\nRetrieving non-existent 'slider_volume': ";
        if (manager.Get("slider_volume", x, y))
        {
            std::cout << "Found at (" << x << ", " << y << ")\n"<<std::endl;
        }
        else
        {
            std::cout << "Not found\n";
        }
    }
    catch(std::exception ex)
    {
        std::cerr << "Test non-existent element error: " << ex.what() << '\n';
    }

    return 0;
}
