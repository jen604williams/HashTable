#pragma once

#include <array>
#include <cstdint>

class UiManager{
public:
    UiManager();
    static constexpr std::uint8_t _maxElements = 100;
    static constexpr std::uint8_t _maxStringLength = 20;

    struct Coordinates{
        std::uint16_t X;
        std::uint16_t Y;
    };
    struct UiElement {
        std::array<char, _maxStringLength> Name; 
        Coordinates Location;
        std::uint16_t NextInCell; // Index of the next element in the cell
    };

    std::array<UiElement, _maxElements> _elements;

    bool Add(const char* name, int x, int y);
    bool Get(const char* name, int& x, int& y);
    bool Modify(const char* name, int x, int y);
    bool Remove(const char* name);
    int ProximitySearch(int x, int y, int D, int* outIndices, int maxOut);

    template <typename Func>
    void Iterate(Func callback)
    {
        for (std::uint8_t i = 0; i < _maxElements; ++i)
        {
            if (_elements.at(i).Name.at(0) != '\0')
            { // Active element
                callback(_elements.at(i).Name.data(), _elements.at(i).Location.X, _elements.at(i).Location.Y);
            }
        }
    }

private:
    //constants 
    static constexpr std::uint16_t _cellSize = 50;
    //TODO: verify what screen size?
    static constexpr std::uint16_t _screenWidth = 480; 
    static constexpr std::uint16_t _screenHeight = 272;
    static constexpr std::uint16_t _gridWidth = (_screenWidth + _cellSize - 1) / _cellSize;
    static constexpr std::uint16_t _gridHeight = (_screenHeight + _cellSize - 1) / _cellSize;
    static constexpr std::uint16_t _hashTableSize = 211; //  Prime number  > (2 * _maxElements)
    const char* _deleted = reinterpret_cast<const char*>(1); 
    static constexpr std::size_t _hashSeed = 5381;
    
    struct HashEntry {
        const char* Key; // Name, nullptr or _deleted
        std::uint8_t IndexValue; //Index in elements array
    };
    
    std::array<std::uint8_t, _maxElements> _freeStack;
    std::uint8_t _freeTop;
    std::array<HashEntry, _hashTableSize> _hashTable;
    std::array<std::array<std::uint16_t, _gridHeight>, _gridWidth> _grid;

    //functions
    std::size_t HashFunction(const char* str);
    int FindSlotInHashTable(const char* name);
    void AddToGrid(std::uint16_t index);
    void RemoveFromGrid(std::uint16_t index);

};