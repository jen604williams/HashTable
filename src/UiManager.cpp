#include "UiManager.h"

// Ensure coordinates remain within valid grid bounds
static inline std::uint16_t ClampToGridBounds(int value, std::uint16_t max)
{
    return (value < 0) ? 0 : (value >= max ? max - 1 : value);
}  

// Constructor: Initialises UI manager elements
UiManager::UiManager() : _freeTop(_maxElements)
{
    // Initialise grid with -1 (empty)
    for (std::uint16_t i = 0; i < _gridWidth; ++i)
    {
        for (std::uint16_t j = 0; j < _gridHeight; ++j)
        {
            _grid.at(i).at(j) = -1;
        }
    }

    // Initialise hash table with nullptr
    for (std::uint16_t i = 0; i < _hashTableSize; ++i)
    {
        _hashTable.at(i) = { nullptr, static_cast<std::uint8_t>(-1) };
    }

    // Initialise free stack with all indices
    for (std::uint8_t i = 0; i < _maxElements; ++i)
    {
        _freeStack.at(i) = i;
    }
}

// DJB2 hash function
std::size_t UiManager::HashFunction(const char* str)
{
    if (!str)
    {
        return 0;
    }
    std::size_t hash = _hashSeed;
    std::uint8_t c = 0;
    while ((c = static_cast<std::uint8_t>(*str++))){
        hash = ((hash << 5) + hash) + c; //equivalent to (hash * 33) + c
    }
    return hash;
}

// Find slot in hash table for a name
int UiManager::FindSlotInHashTable(const char* name)
{
    if (!name)
    {
        return -1;
    }

    std::size_t initialIndex = HashFunction(name) % _hashTableSize;
    std::size_t index = initialIndex;

    do {
        const char* storedKey = _hashTable.at(index).Key;

        if (storedKey == nullptr) 
        {
            return -1;  // Not found (empty slot)
        }
        if ((storedKey != _deleted) && (strcmp(storedKey, name)) == 0)
        {
            return static_cast<int>(index); // Match found
        }
        if (++index == _hashTableSize)
        {
            index = 0;
        }
    } while (index != initialIndex); // Stops when back to initial probe position

    return -1;  // Fully searched, item not found
}

// Add element to grid based on its coordinates
void UiManager::AddToGrid(std::uint16_t index)
{
    std::uint16_t cellX = ClampToGridBounds(_elements.at(index).Location.X / _cellSize, _gridWidth);
    std::uint16_t cellY = ClampToGridBounds(_elements.at(index).Location.Y / _cellSize, _gridHeight);
    // Link element to grid cell
    _elements.at(index).NextInCell = _grid.at(cellX).at(cellY);
    _grid.at(cellX).at(cellY) = index;
}

// Remove element from grid
void UiManager::RemoveFromGrid(std::uint16_t index)
{
    std::uint16_t cellX = ClampToGridBounds(_elements.at(index).Location.X / _cellSize, _gridWidth);
    std::uint16_t cellY = ClampToGridBounds(_elements.at(index).Location.Y / _cellSize, _gridHeight);

    std::uint16_t head = _grid.at(cellX).at(cellY);  
    if (head == static_cast<std::uint16_t>(-1))
    {
        return;
    }

    if (head == index)
    {
        _grid.at(cellX).at(cellY) = _elements.at(index).NextInCell;
        return;
    }

    std::uint16_t prev = head;
    std::uint16_t current = _elements.at(head).NextInCell;
    
    while (current != static_cast<std::uint8_t>(-1))
    {
        if (current == index)
        {
            _elements.at(prev).NextInCell = _elements.at(index).NextInCell;
            return;
        }
        prev = current;
        current = _elements.at(current).NextInCell;
    }
}

// Add a new UI element (fails if duplicate or full)
bool UiManager::Add(const char* name, int x, int y) 
{
    if ((!name) || (strlen(name) > _maxStringLength) || (_freeTop == 0)) 
    {
        return false;
    }
    if (FindSlotInHashTable(name) != -1) 
    {
        return false;  // Duplicate check
    }

    std::uint8_t idx = _freeStack.at(--_freeTop);
    strncpy(_elements.at(idx).Name.data(), name, _maxStringLength);
    _elements.at(idx).Name.at(_maxStringLength - 1) = '\0'; // Ensure null-termination
    _elements.at(idx).Location = { static_cast<std::uint16_t>(x), static_cast<std::uint16_t>(y) };

    // Insert into hash table with linear probing
    std::size_t index = HashFunction(name) % _hashTableSize;
    std::size_t firstDeleted = -1;

    while (_hashTable.at(index).Key) 
    {
        if ((_hashTable.at(index).Key == _deleted) && (firstDeleted == -1)) 
        {
            firstDeleted = index;
        }
        if (++index == _hashTableSize) 
        {
            index = 0;  // Wrap-around without modulo
        }
    }

    if (firstDeleted != -1) 
    {
        index = firstDeleted;
    }

    _hashTable.at(index) = { _elements.at(idx).Name.data(), idx };
    AddToGrid(idx);
    return true;
}


// Retrieve coordinates by name
bool UiManager::Get(const char* name, int& x, int& y)
{
    int slot = FindSlotInHashTable(name);
    if (slot == -1)
    {
        return false;
    } 
    std::uint8_t idx = _hashTable.at(slot).IndexValue;
    x = _elements.at(idx).Location.X;
    y = _elements.at(idx).Location.Y;
    return true;
}

// Modify coordinates by name
bool UiManager::Modify(const char* name, int x, int y)
{
    int slot = FindSlotInHashTable(name);
    if (slot == -1)
    {
        return false;
    }
    std::uint8_t index = _hashTable.at(slot).IndexValue;

    int oldX = _elements.at(index).Location.X;
    int oldY = _elements.at(index).Location.Y;
    _elements.at(index).Location = { static_cast<std::uint16_t>(x), static_cast<std::uint16_t>(y) };

    if (oldX / _cellSize != x / _cellSize || oldY / _cellSize != y / _cellSize)
    {   
        RemoveFromGrid(index);
        AddToGrid(index);
    }
    return true;
}

// Delete element by name
bool UiManager::Remove(const char* name)
{
    int slot = FindSlotInHashTable(name);
    if (slot == -1)
    {
        return false;
    }
    std::uint8_t index = _hashTable.at(slot).IndexValue;

    RemoveFromGrid(index);
    _hashTable.at(slot).Key = _deleted;
    _elements.at(index).Name.fill('\0'); // Clear name
    _freeStack.at(_freeTop++) = index;
    return true;
}

// --- Proximity search (find elements within distance D) ---
int UiManager::ProximitySearch(int x, int y, int D, int* outIndices, int maxOut)
{
    if (D < 0)
    {
        return 0;
    } 
    int D_2 = D * D;
    int count = 0;

    // Clamp search region within screen bounds
    int minX = ClampToGridBounds(x - D, _screenWidth);
    int maxX = ClampToGridBounds(x + D, _screenHeight);
    int minY = ClampToGridBounds(y - D, _screenHeight);
    int maxY = ClampToGridBounds(y + D, _screenHeight);

    std::uint16_t cellXMin = minX / _cellSize;
    std::uint16_t cellXMax = maxX / _cellSize;
    std::uint16_t cellYMin = minY / _cellSize;
    std::uint16_t cellYMax = maxY / _cellSize;

    for (std::uint16_t cx = cellXMin; cx <= cellXMax; ++cx)
    {
        for (std::uint16_t cy = cellYMin; cy <= cellYMax; ++cy)
        {
            if ((cx < 0)|| (cx >= _gridWidth) || (cy < 0) || (cy >= _gridHeight)) 
            {
                continue;
            }
            std::uint16_t index = _grid.at(cx).at(cy);
            std::uint16_t check = static_cast<std::uint16_t>(-1);
            while (index != static_cast<std::uint16_t>(-1))
            {
                int dx = _elements.at(index).Location.X - x;
                int dy = _elements.at(index).Location.Y - y;
                if (((dx * dx) + (dy * dy)) <= D_2) 
                {
                    if (count < maxOut)
                    {
                        outIndices[count] = index;
                    }
                    count++;
                }
                index = _elements.at(index).NextInCell;
            }
        }
    }
    return count;
}

