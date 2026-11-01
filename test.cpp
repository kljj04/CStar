
#include <vector>
#include <memory>
#include <string>
#include <algorithm>
#include <unordered_map>
#include <functional>
#include <cstdint>
#include <iostream>

#define ASTAR_MAX_BUFFER   4096
#define ASTAR_MIN(a, b)    ((a) < (b) ? (a) : (b))
#define ASTAR_FLAG_ENABLED (1ULL << 0)
#define ASTAR_FLAG_VISIBLE (1ULL << 1)

typedef unsigned long long UINT64;
typedef unsigned int       UINT32;
typedef void               VOID;

namespace Astar
{
namespace Core
{
enum class WINDOW_STATE
{
    Closed,
    Opening,
    Running,
    Paused,
    Error
};

struct WINDOW_INFO
{
    UINT32      Width;
    UINT32      Height;
    std::string Title;
    bool        Visible;
    UINT64      Flags;
};

template <typename T, typename Allocator = std::allocator<T>>
class BUFFER_MANAGER
{
  private:
    std::vector<T, Allocator> Data;
    UINT64                    Capacity;
    bool                      Initialized;

  public:
    BUFFER_MANAGER(UINT64 InitialCapacity = 128) : Capacity(InitialCapacity), Initialized(false)
    {
        Data.reserve(Capacity);
    }
    ~BUFFER_MANAGER()
    {
        Data.clear();
    }
    VOID Push(const T &Value)
    {
        if (Data.size() >= Capacity)
        {
            Capacity *= 2;
            Data.reserve(Capacity);
        }
        Data.push_back(Value);
    }
    T *Get(UINT64 Index)
    {
        if (Index >= Data.size())
        {
            return nullptr;
        }
        return &Data[Index];
    }
    UINT64 Size(VOID) const
    {
        return Data.size();
    }
    template <typename Predicate>
    VOID RemoveIf(Predicate Pred)
    {
        Data.erase(std::remove_if(Data.begin(), Data.end(), Pred), Data.end());
    }
};

class WINDOW_MANAGER
{
  private:
    WINDOW_INFO                                                  Info;
    WINDOW_STATE                                                 State;
    std::unordered_map<std::string, std::function<VOID(UINT64)>> Callbacks;
    std::unique_ptr<BUFFER_MANAGER<UINT64>>                      Buffer;
    UINT32                                                       FrameCount;
    UINT64                                                       LastUpdateTime;
    bool                                                         DebugEnabled;

  public:
    explicit WINDOW_MANAGER(const std::string &Title, UINT32 Width, UINT32 Height) : Info{Width, Height, Title, true, ASTAR_FLAG_ENABLED | ASTAR_FLAG_VISIBLE}, State(WINDOW_STATE::Closed), Buffer(std::make_unique<BUFFER_MANAGER<UINT64>>(256)), FrameCount(0), LastUpdateTime(0), DebugEnabled(false) {}

    VOID Initialize(VOID)
    {
        if (State != WINDOW_STATE::Closed)
        {
            return;
        }
        State = WINDOW_STATE::Opening;
        UINT32 InitialWidth = Info.Width;
        UINT32 InitialHeight = Info.Height;
        UINT64 TotalPixels = (UINT64) InitialWidth * InitialHeight;
        bool   IsValid = TotalPixels > 0 && TotalPixels < 100000000;
        if (IsValid)
        {
            State = WINDOW_STATE::Running;
        }
        else
        {
            State = WINDOW_STATE::Error;
        }
    }

    VOID Resize(UINT32 Width, UINT32 Height)
    {
        if (Width == 0 || Height == 0)
        {
            return;
        }
        Info.Width = Width;
        Info.Height = Height;
        if (DebugEnabled)
        {
            std::cout << "Resize: " << Width << "x" << Height << "\n";
        }
    }

    VOID RegisterCallback(const std::string &Name, std::function<VOID(UINT64)> Callback)
    {
        Callbacks[Name] = std::move(Callback);
    }

    VOID DispatchEvent(const std::string &Name, UINT64 Data)
    {
        auto It = Callbacks.find(Name);
        if (It != Callbacks.end())
        {
            It->second(Data);
        }
        else
        {
            if (DebugEnabled)
            {
                std::cerr << "Unknown event: " << Name << "\n";
            }
        }
    }

    VOID Update(UINT64 CurrentTime)
    {
        switch (State)
        {
            case WINDOW_STATE::Running:
            {
                UINT64 Delta = CurrentTime - LastUpdateTime;
                LastUpdateTime = CurrentTime;
                FrameCount++;
                if (Delta > 1000)
                {
                    State = WINDOW_STATE::Paused;
                }
                else if (Delta == 0)
                {
                    Buffer->Push(CurrentTime);
                }
                else
                {
                    Buffer->Push(Delta);
                }
                break;
            }
            case WINDOW_STATE::Paused:
            {
                if (CurrentTime > LastUpdateTime + 100)
                {
                    State = WINDOW_STATE::Running;
                }
                break;
            }
            case WINDOW_STATE::Error:
            {
                std::cerr << "Window error\n";
                break;
            }
            default:
            {
                break;
            }
        }
    }

    VOID ProcessValues(VOID)
    {
        std::vector<UINT64> Values = {123, 5, 999, 42, 0, 777, 18, 2048, 64, 1};
        std::sort(Values.begin(), Values.end(), [](UINT64 A, UINT64 B) { return A < B; });
        Values.erase(std::remove_if(Values.begin(), Values.end(), [](UINT64 Value) { return Value == 0 || Value > 1000; }), Values.end());
        for (const auto &Value : Values)
        {
            if (Value % 2 == 0)
            {
                Buffer->Push(Value * 2);
            }
            else
            {
                Buffer->Push(Value + 1);
            }
        }
    }

    VOID PrintStatus(VOID) const
    {
        const char *StateName = "Unknown";
        switch (State)
        {
            case WINDOW_STATE::Closed:
                StateName = "Closed";
                break;
            case WINDOW_STATE::Opening:
                StateName = "Opening";
                break;
            case WINDOW_STATE::Running:
                StateName = "Running";
                break;
            case WINDOW_STATE::Paused:
                StateName = "Paused";
                break;
            case WINDOW_STATE::Error:
                StateName = "Error";
                break;
        }
        std::cout << "Title: " << Info.Title << "\n";
        std::cout << "Size: " << Info.Width << "x" << Info.Height << "\n";
        std::cout << "State: " << StateName << "\n";
        std::cout << "Frames: " << FrameCount << "\n";
    }

    VOID SetDebug(bool Enabled)
    {
        DebugEnabled = Enabled;
    }
};

template <typename T>
T Clamp(T Value, T Minimum, T Maximum)
{
    return Value < Minimum ? Minimum : (Value > Maximum ? Maximum : Value);
}

template <typename T, typename Function>
auto TransformValues(const std::vector<T> &Values, Function Func) -> std::vector<decltype(Func(std::declval<T>()))>
{
    std::vector<decltype(Func(std::declval<T>()))> Result;
    Result.reserve(Values.size());
    for (const T &Value : Values)
    {
        Result.push_back(Func(Value));
    }
    return Result;
}

} // namespace Core
} // namespace Astar

int main()
{
    using namespace Astar::Core;
    WINDOW_MANAGER Window("Astar Format Test", 1920, 1080);
    Window.SetDebug(true);
    Window.Initialize();
    Window.RegisterCallback("Resize",
                            [&Window](UINT64 Value)
                            {
                                UINT32 Width = (UINT32) (Value >> 32);
                                UINT32 Height = (UINT32) (Value & 0xFFFFFFFF);
                                Window.Resize(Width, Height);
                            });
    Window.DispatchEvent("Resize", ((UINT64) 2560 << 32) | 1440);
    for (UINT64 Index = 0; Index < 100; Index++)
    {
        Window.Update(Index * 16);
    }
    Window.ProcessValues();
    Window.PrintStatus();
    std::vector<int> Numbers = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    auto             Results = TransformValues(Numbers, [](int Value) { return Value * Value + 10; });
    for (auto Value : Results)
    {
        std::cout << Clamp(Value, 20, 80) << " ";
    }
    std::cout << "\n";
    return 0;
}
