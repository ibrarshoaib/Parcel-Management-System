#include <fstream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <cstdio>
using namespace std;

// Parcel searching, updating and report functions

const string parcelFile = "records.txt";
string fixText(string value);
bool checkPhone(string phone);
bool checkWeight(string value, float &weight);
float calculateDeliveryCharges(float weight);

string formatParcelNumber(float value)
{
    char numberText[40];
    sprintf(numberText, "%.2f", value);
    return string(numberText);
}

int splitParcelLine(string line, string parts[], int size)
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

string joinParcelLine(string parts[], int count)
{
    string line = "";

    for (int i = 0; i < count; i++)
    {
        if (i > 0)
            line += "|";
        line += parts[i];
    }

    return line;
}

bool validParcelStatus(string status)
{
    if (status == "Booked" ||
        status == "Picked Up" ||
        status == "In Transit" ||
        status == "Out for Delivery" ||
        status == "Delivered" ||
        status == "Cancelled")
        return true;

    return false;
}

bool statusChangeAllowed(string oldStatus, string newStatus)
{
    // Delivered and cancelled parcels are complete records and cannot be reopened.
    if (oldStatus == "Cancelled" && newStatus != "Cancelled")
        return false;

    if (oldStatus == "Delivered" && newStatus != "Delivered")
        return false;

    if (oldStatus == "Booked" &&
        (newStatus == "In Transit" ||
         newStatus == "Out for Delivery" ||
         newStatus == "Delivered"))
        return false;

    if (oldStatus == "Picked Up" &&
        (newStatus == "Booked" || newStatus == "Delivered"))
        return false;

    return true;
}

string findParcel(string trackingID)
{
    ifstream inFile(parcelFile.c_str());

    if (!inFile)
        return "Could not open records.txt.";

    string line;

    while (getline(inFile, line))
    {
        string parts[13];
        int count = splitParcelLine(line, parts, 13);

        if (count >= 13 && parts[0] == trackingID)
        {
            inFile.close();

            return "PARCEL DETAILS\n\n"
                   "Tracking ID: " + parts[0] +
                   "\nSender: " + parts[1] +
                   "\nSender phone: " + parts[2] +
                   "\nReceiver: " + parts[3] +
                   "\nReceiver phone: " + parts[4] +
                   "\nWeight: " + formatParcelNumber((float)atof(parts[5].c_str())) + " kg" +
                   "\nCharges: Rs. " + formatParcelNumber((float)atof(parts[6].c_str())) +
                   "\nStatus: " + parts[7] +
                   "\nPickup address: " + parts[8] +
                   "\nDelivery address: " + parts[9] +
                   "\nBooking date: " + parts[10] +
                   "\nHistory: " + parts[11] +
                   "\nCurrent location: " + parts[12];
        }
    }

    inFile.close();
    return "Parcel not found. Check the tracking ID.";
}

string changeParcelStatus(string trackingID, string newStatus, string location)
{
    trackingID = fixText(trackingID);
    newStatus = fixText(newStatus);
    location = fixText(location);

    if (trackingID.empty())
        return "Error: Load a parcel first.";

    if (newStatus.empty() && location.empty())
        return "No status or location change was entered.";

    if (!newStatus.empty() && !validParcelStatus(newStatus))
        return "Error: Select a valid status.";

    // Rewrite every row so parcels other than the selected one stay unchanged.
    ifstream inFile(parcelFile.c_str());
    ofstream tempFile("records_temp.txt");

    if (!inFile || !tempFile)
        return "Error: Could not open the records file.";

    string line;
    bool found = false;
    bool changed = false;

    while (getline(inFile, line))
    {
        string parts[13];
        int count = splitParcelLine(line, parts, 13);

        if (count >= 13 && parts[0] == trackingID)
        {
            found = true;

            if (!newStatus.empty())
            {
                if (!statusChangeAllowed(parts[7], newStatus))
                {
                    tempFile << line << endl;
                    continue;
                }

                if (parts[7] != newStatus)
                {
                    time_t now = time(0);
                    tm *localTime = localtime(&now);
                    char dateTime[30];
                    strftime(dateTime, sizeof(dateTime), "%Y-%m-%d %H:%M", localTime);

                    parts[7] = newStatus;
                    if (parts[11].empty())
                        parts[11] = "[" + string(dateTime) + "] " + newStatus;
                    else
                        parts[11] += " -> [" + string(dateTime) + "] " + newStatus;
                    changed = true;
                }
            }

            if (!location.empty() && parts[12] != location)
            {
                parts[12] = location;
                changed = true;
                if (!parts[11].empty())
                    parts[11] += " -> Location: " + location;
            }

            line = joinParcelLine(parts, count);
        }

        tempFile << line << endl;
    }

    inFile.close();
    tempFile.close();

    if (changed)
    {
        remove(parcelFile.c_str());
        rename("records_temp.txt", parcelFile.c_str());
        return "Parcel updated successfully.";
    }

    remove("records_temp.txt");

    if (found)
        return "No changes were made or the status change is not allowed.";

    return "Parcel not found.";
}

string editParcelDetails(string trackingID, string receiver,
                         string phone, string weightText, string address)
{
    trackingID = fixText(trackingID);
    receiver = fixText(receiver);
    phone = fixText(phone);
    address = fixText(address);

    if (trackingID.empty())
        return "Error: Tracking ID is required.";

    if (!phone.empty() && !checkPhone(phone))
        return "Error: Enter a valid receiver phone number.";

    ifstream inFile(parcelFile.c_str());
    ofstream tempFile("records_temp.txt");

    if (!inFile || !tempFile)
        return "Error: Could not open records file.";

    string line;
    bool found = false;
    bool changed = false;
    bool badWeight = false;

    while (getline(inFile, line))
    {
        string parts[13];
        int count = splitParcelLine(line, parts, 13);

        if (count >= 13 && parts[0] == trackingID)
        {
            found = true;

            if (!receiver.empty() && parts[3] != receiver)
            {
                parts[3] = receiver;
                changed = true;
            }

            if (!phone.empty() && parts[4] != phone)
            {
                parts[4] = phone;
                changed = true;
            }

            if (!address.empty() && parts[9] != address)
            {
                parts[9] = address;
                changed = true;
            }

            if (!weightText.empty())
            {
                float weight = 0;
                if (!checkWeight(weightText, weight))
                    badWeight = true;
                else
                {
                    // A weight edit also changes the delivery charge.
                    parts[5] = formatParcelNumber(weight);
                    parts[6] = formatParcelNumber(calculateDeliveryCharges(weight));
                    changed = true;
                }
            }

            line = joinParcelLine(parts, count);
        }

        tempFile << line << endl;
    }

    inFile.close();
    tempFile.close();

    if (badWeight)
    {
        remove("records_temp.txt");
        return "Error: Weight must be above 0 and not more than 100 kg.";
    }

    if (changed)
    {
        remove(parcelFile.c_str());
        rename("records_temp.txt", parcelFile.c_str());
        return "Parcel information updated successfully.";
    }

    remove("records_temp.txt");

    if (found)
        return "No new information was entered.";

    return "Parcel not found.";
}

int countParcelStatus(string status)
{
    ifstream inFile(parcelFile.c_str());
    string line;
    int total = 0;

    while (getline(inFile, line))
    {
        string parts[13];
        int count = splitParcelLine(line, parts, 13);

        if (count >= 13 && parts[7] == status)
            total++;
    }

    inFile.close();
    return total;
}
