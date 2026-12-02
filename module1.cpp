#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <iomanip>
#include <cstdlib>
#include <cctype>
using namespace std;

// Parcel booking and file saving functions

const string bookingFile = "records.txt";

string fixText(string value)
{
    // Replace characters that would otherwise break the pipe-separated record format.
    for (int i = 0; i < (int)value.length(); i++)
    {
        if (value[i] == '|')
            value[i] = '/';
        if (value[i] == '\n' || value[i] == '\r')
            value[i] = ' ';
    }
    return value;
}

int splitBookingLine(string line, string parts[], int size)
{
    int count = 0;
    int start = 0;

    for (int i = 0; i <= (int)line.length() && count < size; i++)
    {
        if (i == (int)line.length() || line[i] == '|')
        {
            parts[count] = line.substr(start, i - start);
            count++;
            start = i + 1;
        }
    }
    return count;
}

bool checkPhone(string phone)
{
    if (phone.length() < 7 || phone.length() > 18)
        return false;

    for (int i = 0; i < (int)phone.length(); i++)
    {
        if (!isdigit(phone[i]) && phone[i] != '+' &&
            phone[i] != '-' && phone[i] != ' ')
            return false;
    }
    return true;
}

bool checkWeight(string value, float &weight)
{
    if (value.empty())
        return false;

    int dots = 0;
    for (int i = 0; i < (int)value.length(); i++)
    {
        if (value[i] == '.')
            dots++;
        else if (!isdigit(value[i]))
            return false;
    }

    if (dots > 1)
        return false;

    weight = (float)atof(value.c_str());

    if (weight <= 0 || weight > 100)
        return false;

    return true;
}

float calculateDeliveryCharges(float weight)
{
    float charges;

    // The first kilogram has a base price; each heavier tier adds its own rate.
    if (weight <= 1)
        charges = 150;
    else if (weight <= 5)
        charges = 150 + (weight - 1) * 50;
    else if (weight <= 10)
        charges = 350 + (weight - 5) * 40;
    else
        charges = 550 + (weight - 10) * 35;

    return charges;
}

int getLastTrackingNumber()
{
    ifstream inFile(bookingFile.c_str());
    string line;
    int lastNumber = 1000;

    // Continue after the highest ID already stored, even if records were removed.
    while (getline(inFile, line))
    {
        string parts[13];
        int count = splitBookingLine(line, parts, 13);

        if (count >= 12 && parts[0].length() > 2)
        {
            if (parts[0].substr(0, 2) == "PP")
            {
                int number = atoi(parts[0].substr(2).c_str());
                if (number > lastNumber)
                    lastNumber = number;
            }
        }
    }

    inFile.close();
    return lastNumber;
}

string makeNewTrackingID()
{
    int number = getLastTrackingNumber() + 1;
    stringstream id;
    id << "PP" << number;
    return id.str();
}

float getDeliveryChargeEstimate(string weightText)
{
    float weight = 0;
    if (!checkWeight(weightText, weight))
        return -1;
    return calculateDeliveryCharges(weight);
}

string addNewParcel(string sender, string senderPhone,
                    string receiver, string receiverPhone,
                    string weightText, string pickup, string delivery)
{
    sender = fixText(sender);
    senderPhone = fixText(senderPhone);
    receiver = fixText(receiver);
    receiverPhone = fixText(receiverPhone);
    pickup = fixText(pickup);
    delivery = fixText(delivery);

    if (sender.empty() || senderPhone.empty() || receiver.empty() ||
        receiverPhone.empty() || weightText.empty() ||
        pickup.empty() || delivery.empty())
        return "Error: Please complete all booking fields.";

    if (!checkPhone(senderPhone))
        return "Error: Enter a valid sender phone number.";

    if (!checkPhone(receiverPhone))
        return "Error: Enter a valid receiver phone number.";

    float weight = 0;
    if (!checkWeight(weightText, weight))
        return "Error: Weight must be above 0 and not more than 100 kg.";

    string id = makeNewTrackingID();

    float charges = calculateDeliveryCharges(weight);

    ofstream outFile(bookingFile.c_str(), ios::app);
    if (!outFile)
        return "Error: records.txt could not be opened.";

    outFile << id << "|"
            << sender << "|"
            << senderPhone << "|"
            << receiver << "|"
            << receiverPhone << "|"
            << fixed << setprecision(2) << weight << "|"
            << fixed << setprecision(2) << charges << "|"
            << "Booked" << "|"
            << pickup << "|"
            << delivery << "|"
            << "Booking Date" << "|"
            << "Booked" << "|"
            << pickup << endl;

    outFile.close();

    return "Success: Parcel booked. Tracking ID: " + id +
           " | Charges: Rs. " + to_string((int)charges);
}

string getDashboardSummary()
{
    ifstream inFile(bookingFile.c_str());
    string line;
    int total = 0;
    int pending = 0;
    int transit = 0;
    int delivered = 0;

    while (getline(inFile, line))
    {
        string parts[13];
        int count = splitBookingLine(line, parts, 13);

        if (count >= 13)
        {
            total++;

            if (parts[7] == "Booked" || parts[7] == "Picked Up")
                pending++;
            else if (parts[7] == "In Transit" ||
                     parts[7] == "Out for Delivery")
                transit++;
            else if (parts[7] == "Delivered")
                delivered++;
        }
    }

    inFile.close();

    return to_string(total) + "|" + to_string(pending) + "|" +
           to_string(transit) + "|" + to_string(delivered);
}

int countAllParcels()
{
    ifstream inFile(bookingFile.c_str());
    string line;
    int count = 0;

    while (getline(inFile, line))
    {
        string parts[13];
        if (splitBookingLine(line, parts, 13) >= 13)
            count++;
    }

    return count;
}

