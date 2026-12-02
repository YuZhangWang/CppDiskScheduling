/*
 * @author: YuZhangWang
 * @date: 2022-02-13 17:30:58
 * @link: https://yuzhang.wang/
 */

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

struct ScheduleResult
{
    std::vector<int> VisitOrder;
    long long TotalMovement;
};

static int ReadInteger(const std::string& PromptText, int MinimumValue)
{
    while (true)
    {
        std::cout << PromptText;
        std::string InputText;
        if (!std::getline(std::cin, InputText))
        {
            return -1;
        }

        try
        {
            std::size_t ParsedCharacters = 0;
            const int Value = std::stoi(InputText, &ParsedCharacters);
            if (ParsedCharacters == InputText.size() && Value >= MinimumValue)
            {
                return Value;
            }
        }
        catch (const std::exception&)
        {
        }

        std::cout << "输入无效，请输入不小于 " << MinimumValue << " 的整数。\n";
    }
}

static std::vector<int> ReadRequestsFromConsole()
{
    while (true)
    {
        std::cout << "请输入磁道请求序列（空格分隔）：";
        std::string InputText;
        if (!std::getline(std::cin, InputText))
        {
            return {};
        }

        std::istringstream InputBuffer(InputText);
        std::vector<int> Requests;
        int Track = 0;
        bool IsValid = true;
        while (InputBuffer >> Track)
        {
            if (Track < 0)
            {
                IsValid = false;
                break;
            }
            Requests.push_back(Track);
        }

        if (IsValid && !Requests.empty() && InputBuffer.eof())
        {
            return Requests;
        }

        std::cout << "请求序列必须是非空的非负整数列表。\n";
    }
}

static bool TryReadRequestsFromFile(const std::string& FileName, std::vector<int>& Requests)
{
    std::ifstream InputFile(FileName);
    if (!InputFile)
    {
        return false;
    }

    int Track = 0;
    while (InputFile >> Track)
    {
        if (Track < 0)
        {
            return false;
        }
        Requests.push_back(Track);
    }

    return !Requests.empty() && InputFile.eof();
}

static long long CalculateMovementByOrder(const std::vector<int>& Requests, int CurrentTrack)
{
    long long TotalMovement = 0;
    for (const int Track : Requests)
    {
        TotalMovement += std::abs(CurrentTrack - Track);
        CurrentTrack = Track;
    }
    return TotalMovement;
}

static ScheduleResult CalculateFirstComeFirstServed(const std::vector<int>& Requests, int CurrentTrack)
{
    ScheduleResult Result{Requests, 0};
    Result.TotalMovement = CalculateMovementByOrder(Result.VisitOrder, CurrentTrack);
    return Result;
}

static ScheduleResult CalculateShortestSeekTimeFirst(const std::vector<int>& Requests, int CurrentTrack)
{
    std::vector<int> SortedRequests = Requests;
    std::sort(SortedRequests.begin(), SortedRequests.end());

    const auto UpperBound = std::upper_bound(SortedRequests.begin(), SortedRequests.end(), CurrentTrack);
    int RightIndex = static_cast<int>(std::distance(SortedRequests.begin(), UpperBound));
    int LeftIndex = RightIndex - 1;

    ScheduleResult Result{{}, 0};
    while (LeftIndex >= 0 || RightIndex < static_cast<int>(SortedRequests.size()))
    {
        int NextIndex = -1;
        if (LeftIndex >= 0 && RightIndex < static_cast<int>(SortedRequests.size()))
        {
            const int LeftDistance = CurrentTrack - SortedRequests[LeftIndex];
            const int RightDistance = SortedRequests[RightIndex] - CurrentTrack;
            NextIndex = LeftDistance <= RightDistance ? LeftIndex-- : RightIndex++;
        }
        else if (LeftIndex >= 0)
        {
            NextIndex = LeftIndex--;
        }
        else
        {
            NextIndex = RightIndex++;
        }

        const int NextTrack = SortedRequests[NextIndex];
        Result.TotalMovement += std::abs(CurrentTrack - NextTrack);
        CurrentTrack = NextTrack;
        Result.VisitOrder.push_back(NextTrack);
    }

    return Result;
}

static ScheduleResult CalculateElevator(const std::vector<int>& Requests, int CurrentTrack, bool IsMovingUp)
{
    std::vector<int> SortedRequests = Requests;
    std::sort(SortedRequests.begin(), SortedRequests.end());

    const auto FirstNotLess = std::lower_bound(SortedRequests.begin(), SortedRequests.end(), CurrentTrack);
    const auto FirstGreater = std::upper_bound(SortedRequests.begin(), SortedRequests.end(), CurrentTrack);
    ScheduleResult Result{{}, 0};

    if (IsMovingUp)
    {
        Result.VisitOrder.insert(Result.VisitOrder.end(), FirstNotLess, SortedRequests.end());
        Result.VisitOrder.insert(Result.VisitOrder.end(), std::make_reverse_iterator(FirstNotLess),
                                 SortedRequests.rend());
    }
    else
    {
        Result.VisitOrder.insert(Result.VisitOrder.end(), std::make_reverse_iterator(FirstGreater),
                                 SortedRequests.rend());
        Result.VisitOrder.insert(Result.VisitOrder.end(), FirstGreater, SortedRequests.end());
    }

    Result.TotalMovement = CalculateMovementByOrder(Result.VisitOrder, CurrentTrack);
    return Result;
}

static void PrintSchedule(const char* AlgorithmName, const ScheduleResult& Result)
{
    std::cout << AlgorithmName << " 访问顺序：";
    for (const int Track : Result.VisitOrder)
    {
        std::cout << Track << ' ';
    }
    std::cout << "\n移动总道数：" << Result.TotalMovement << "\n\n";
}

int main(int ArgumentCount, char* ArgumentValues[])
{
    std::vector<int> Requests;
    const std::string FileName = ArgumentCount > 1 ? ArgumentValues[1] : "cidao.txt";
    if (!TryReadRequestsFromFile(FileName, Requests))
    {
        std::cout << "未能从 " << FileName << " 读取有效请求，改为手工输入。\n";
        Requests = ReadRequestsFromConsole();
    }

    if (Requests.empty())
    {
        std::cout << "没有可调度的磁道请求。\n";
        return 1;
    }

    const int CurrentTrack = ReadInteger("请输入当前磁道号：", 0);
    if (CurrentTrack < 0)
    {
        std::cout << "输入已结束，程序退出。\n";
        return 1;
    }

    while (true)
    {
        std::cout << "磁盘调度菜单\n"
                  << "1. 先来先服务\n"
                  << "2. 最短寻道时间优先\n"
                  << "3. 电梯调度（SCAN）\n"
                  << "4. 退出\n";
        const int Choice = ReadInteger("请选择：", 0);
        if (Choice < 0 || Choice == 4)
        {
            break;
        }

        switch (Choice)
        {
        case 1:
            PrintSchedule("先来先服务", CalculateFirstComeFirstServed(Requests, CurrentTrack));
            break;
        case 2:
            PrintSchedule("最短寻道时间优先", CalculateShortestSeekTimeFirst(Requests, CurrentTrack));
            break;
        case 3:
        {
            const int Direction = ReadInteger("移动方向（1=向大磁道，0=向小磁道）：", 0);
            if (Direction < 0)
            {
                return 0;
            }
            PrintSchedule("电梯调度", CalculateElevator(Requests, CurrentTrack, Direction == 1));
            break;
        }
        default:
            std::cout << "没有该选项，请重新选择。\n";
            break;
        }
    }

    return 0;
}
