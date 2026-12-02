#include "raylib.h"
#include <string>
#include <cstdlib>
#include <cstdio>
#include <fstream>
using namespace std;

// Functions used from the backend files
string addNewParcel(string, string, string, string, string, string, string);
float getDeliveryChargeEstimate(string);
string findParcel(string);
string changeParcelStatus(string, string, string);
string editParcelDetails(string, string, string, string, string);
string getDashboardSummary();
int countParcelStatus(string);
int countAllParcels();

const int screenWidth = 1366;
const int screenHeight = 768;

// Simple page numbers keep navigation within basic PF concepts.
const int LOGIN_PAGE = 0;
const int DASHBOARD_PAGE = 1;
const int CREATE_PAGE = 2;
const int UPDATE_PAGE = 3;
const int ALL_PARCELS_PAGE = 4;
const int REPORT_PAGE = 5;
int currentPage = LOGIN_PAGE;

Color navy = {16, 41, 76, 255};
Color navy2 = {40, 69, 99, 255};
Color copper = {197, 109, 50, 255};
Color background = {244, 241, 233, 255};
Color whiteColor = {255, 255, 255, 255};
Color textColor = {43, 50, 58, 255};
Color grey = {102, 112, 121, 255};
Color borderColor = {222, 216, 203, 255};
Color successColor = {40, 69, 99, 255};
Color red = {166, 91, 76, 255};

Font uiFont;
Font boldFont;
bool customFontLoaded = false;
bool boldFontLoaded = false;
Texture2D parcelPointMark = {0};
bool parcelPointMarkLoaded = false;

void drawText(const char *text, int x, int y, int size, Color color)
{
    // Regular-weight text keeps typed values and placeholders easy to read.
    if (customFontLoaded)
        DrawTextEx(uiFont, text, (Vector2){(float)x, (float)y}, (float)size, 1.0f, color);
    else
        DrawText(text, x, y, size, color);
}

void drawBoldText(const char *text, int x, int y, int size, Color color)
{
    if (boldFontLoaded)
        DrawTextEx(boldFont, text, (Vector2){(float)x, (float)y}, (float)size, 1.0f, color);
    else
        drawText(text, x, y, size, color);
}

void drawParcelPointMark(float x, float y, float size)
{
    if (!parcelPointMarkLoaded)
        return;

    Rectangle source = {0, 0, (float)parcelPointMark.width, (float)parcelPointMark.height};
    Rectangle destination = {x, y, size, size};
    DrawTexturePro(parcelPointMark, source, destination, (Vector2){0, 0}, 0.0f, WHITE);
}

string username = "";
string password = "";
string message = "";
Color messageColor = successColor;
float messageTime = 0;

string senderName = "";
string senderPhone = "";
string receiverName = "";
string receiverPhone = "";
string parcelWeight = "";
string pickupAddress = "";
string deliveryAddress = "";

string updateID = "";
string loadedDetails = "";
string updateStatus = "";
string updateLocation = "";
bool cancelMode = false;
string editReceiver = "";
string editPhone = "";
string editWeight = "";
string editAddress = "";

int activeInput = -1;
bool parcelFound = false;
int editMode = 0; // 0 = choose action, 1 = update status, 2 = edit details
int allParcelCount = 0;
int parcelScrollOffset = 0;
const int visibleParcelRows = 8;

Rectangle createBoxes[7] = {
    {300, 220, 350, 48}, {700, 220, 350, 48},
    {300, 325, 350, 48}, {700, 325, 350, 48},
    {300, 430, 350, 48}, {700, 430, 350, 48},
    {300, 585, 970, 48}
};

void showMessage(string text, Color color = successColor)
{
    message = text;
    messageColor = color;
    messageTime = 4.5f;
}

void drawLabel(string label, int x, int y)
{
    drawBoldText(label.c_str(), x, y, 17, textColor);
}

void drawInput(Rectangle box, string label, string value, int id, bool secret = false)
{
    drawLabel(label, (int)box.x, (int)box.y - 25);
    DrawRectangleRounded(box, 0.12f, 8, whiteColor);
    DrawRectangleRoundedLinesEx(box, 0.12f, 8, 1.5f, activeInput == id ? copper : borderColor);

    string shown = value;
    if (secret)
        shown = string(value.length(), '*');

    if (shown.empty() && activeInput != id)
        drawText("Click to enter", (int)box.x + 13, (int)box.y + 13, 17, grey);
    else
        drawText(shown.c_str(), (int)box.x + 13, (int)box.y + 12, 18, textColor);
}

void typeText(string &value, int limit = 70)
{
    int key = GetCharPressed();
    while (key > 0)
    {
        if (key >= 32 && key <= 125 && (int)value.length() < limit)
            value += (char)key;
        key = GetCharPressed();
    }

    if (IsKeyPressed(KEY_BACKSPACE) && !value.empty())
        value.pop_back();
}

Vector2 getVirtualMousePosition();
void drawCard(Rectangle box);

// Keep focus and typing behavior consistent across every form.
void handleInputFields(Rectangle boxes[], const char *labels[], string *values[],
                       const int limits[], int count, int firstId)
{
    for (int i = 0; i < count; i++)
        drawInput(boxes[i], labels[i], *values[i], firstId + i);

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        activeInput = -1;
        for (int i = 0; i < count; i++)
            if (CheckCollisionPointRec(getVirtualMousePosition(), boxes[i]))
                activeInput = firstId + i;
    }

    int index = activeInput - firstId;
    if (index >= 0 && index < count)
        typeText(*values[index], limits[index]);
}

void drawMetricCards(const char *labels[], int values[], Color colors[],
                     int count, int y, int height, bool boldLabels = false)
{
    for (int i = 0; i < count; i++)
    {
        int x = 290 + i * 250;
        drawCard({(float)x, (float)y, 220, (float)height});
        DrawRectangle(x, y, 5, height, colors[i]);
        if (boldLabels)
            drawBoldText(labels[i], x + 18, y + 22, 16, textColor);
        else
            drawText(labels[i], x + 20, y + 24, 15, grey);
        if (boldLabels)
            drawBoldText(TextFormat("%d", values[i]), x + 18, y + 62, 34, navy);
        else
            drawText(TextFormat("%d", values[i]), x + 20, y + 62, 37, navy);
    }
}

// Both dashboard and report totals come from the same saved-record summary.
void readDashboardCounts(int &total, int &pending, int &transit, int &delivered)
{
    string summary = getDashboardSummary();
    sscanf(summary.c_str(), "%d|%d|%d|%d", &total, &pending, &transit, &delivered);
}

void drawCountRow(const char *label, int value, int labelX, int valueX,
                  int y, Color color)
{
    drawText(label, labelX, y, 17, textColor);
    drawBoldText(TextFormat("%d", value), valueX, y, 18, color);
}

Vector2 getVirtualMousePosition()
{
    // Scale mouse coordinates back to the fixed canvas used by the page layouts.
    Vector2 mouse = GetMousePosition();
    float scale = (float)GetScreenWidth() / screenWidth;
    float scaleY = (float)GetScreenHeight() / screenHeight;
    float zoom = scale < scaleY ? scale : scaleY;
    float offsetX = (GetScreenWidth() - screenWidth * zoom) / 2.0f;
    float offsetY = (GetScreenHeight() - screenHeight * zoom) / 2.0f;
    Vector2 virtualMouse = {(mouse.x - offsetX) / zoom, (mouse.y - offsetY) / zoom};
    return virtualMouse;
}

bool clicked(Rectangle box)
{
    return CheckCollisionPointRec(getVirtualMousePosition(), box) &&
           IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void drawButton(Rectangle box, string label, Color color)
{
    bool hover = CheckCollisionPointRec(getVirtualMousePosition(), box);
    DrawRectangleRounded(box, 0.16f, 8, hover ? ColorBrightness(color, 0.12f) : color);
    int width = MeasureText(label.c_str(), 17);
    drawBoldText(label.c_str(), (int)(box.x + (box.width - width) / 2),
                 (int)(box.y + (box.height - 17) / 2), 17, WHITE);
}

void drawCard(Rectangle box)
{
    DrawRectangleRounded(box, 0.12f, 8, whiteColor);
    DrawRectangleRoundedLines(box, 0.12f, 8, borderColor);
}

void drawHeader(string title, string subtitle)
{
    DrawRectangle(250, 0, screenWidth - 250, 104, whiteColor);
    DrawLine(250, 103, screenWidth, 103, borderColor);
    drawBoldText(title.c_str(), 290, 25, 29, navy);
    drawText(subtitle.c_str(), 291, 62, 15, grey);
}

void drawSidebar()
{
    DrawRectangle(0, 0, 250, screenHeight, navy);
    drawParcelPointMark(22, 22, 46);
    drawBoldText("PARCEL POINT", 78, 34, 21, WHITE);
    DrawLine(25, 96, 225, 96, (Color){77, 93, 107, 255});

    const char *menuLabels[5] = {"Dashboard", "Create New Parcel",
                                 "Update Parcel", "All Parcels",
                                 "Delivery Reports"};
    int menuPages[5] = {DASHBOARD_PAGE, CREATE_PAGE, UPDATE_PAGE,
                        ALL_PARCELS_PAGE, REPORT_PAGE};

    int y = 125;
    for (int i = 0; i < 5; i++)
    {
        Rectangle item = {15, (float)y, 220, 50};
        bool selected = currentPage == menuPages[i];
        bool hover = CheckCollisionPointRec(getVirtualMousePosition(), item);

        if (selected)
            DrawRectangleRounded(item, 0.16f, 8, copper);
        else if (hover)
            DrawRectangleRounded(item, 0.16f, 8, navy2);

        drawBoldText(menuLabels[i], 35, y + 15, 17, WHITE);

        if (clicked(item))
        {
            currentPage = menuPages[i];
            activeInput = -1;
            cancelMode = false;
            if (currentPage == ALL_PARCELS_PAGE)
            {
                allParcelCount = countAllParcels();
                parcelScrollOffset = 0;
            }
        }
        y += 62;
    }

    DrawLine(25, 540, 225, 540, (Color){77, 93, 107, 255});
    drawText("SIGNED IN AS", 30, 565, 11, (Color){229, 232, 231, 255});
    drawText("Administrator", 30, 590, 16, WHITE);

    Rectangle logout = {35, 692, 180, 40};
    drawButton(logout, "Logout", (Color){142, 76, 62, 255});
    if (clicked(logout))
    {
        currentPage = LOGIN_PAGE;
        password = "";
        activeInput = -1;
    }
}

void drawNotice()
{
    if (message.empty() || messageTime <= 0)
        return;

    messageTime -= GetFrameTime();
    Rectangle box = {285, 700, 1045, 42};
    DrawRectangleRounded(box, 0.14f, 8, messageColor);
    drawText(message.c_str(), 305, 713, 15, WHITE);
}

void clearBookingForm()
{
    senderName = "";
    senderPhone = "";
    receiverName = "";
    receiverPhone = "";
    parcelWeight = "";
    pickupAddress = "";
    deliveryAddress = "";
}

void drawLogin()
{
    DrawRectangle(0, 0, 600, screenHeight, navy);
    DrawRectangle(0, 0, 8, screenHeight, copper);

    drawParcelPointMark(82, 67, 64);
    drawBoldText("PARCEL POINT", 158, 82, 35, WHITE);
    DrawLine(78, 190, 490, 190, (Color){77, 93, 107, 255});
    drawBoldText("PARCEL OPERATIONS", 80, 242, 14, copper);
    drawBoldText("Book and track", 78, 278, 32, WHITE);
    drawBoldText("every delivery.", 78, 318, 32, WHITE);
    drawText("View bookings, update progress, and keep", 80, 380, 17,
             (Color){229, 232, 231, 255});
    drawText("parcel records together.", 80, 406, 17,
             (Color){229, 232, 231, 255});
    DrawLine(80, 474, 490, 474, (Color){77, 93, 107, 255});
    drawBoldText("BOOK  |  TRACK  |  DELIVER", 80, 500, 14, copper);

    drawCard({700, 170, 500, 440});
    drawBoldText("Administrator sign in", 760, 208, 27, navy);
    drawText("Use your administrator account to continue.", 762, 248, 15, grey);

    Rectangle userBox = {760, 322, 390, 48};
    Rectangle passBox = {760, 420, 390, 48};
    drawInput(userBox, "Username", username, 20);
    drawInput(passBox, "Password", password, 21, true);

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        if (CheckCollisionPointRec(getVirtualMousePosition(), userBox)) activeInput = 20;
        else if (CheckCollisionPointRec(getVirtualMousePosition(), passBox)) activeInput = 21;
        else activeInput = -1;
    }

    if (activeInput == 20) typeText(username, 30);
    if (activeInput == 21) typeText(password, 30);

    Rectangle loginButton = {810, 526, 280, 42};
    drawButton(loginButton, "Sign In", copper);
    if (clicked(loginButton))
    {
        if (username == "admin" && password == "1234")
        {
            currentPage = DASHBOARD_PAGE;
            showMessage("Welcome to Parcel Point.");
        }
        else
            showMessage("Incorrect username or password.", red);
    }

    drawBoldText("Project by Faiqa Chaudhry & Ibrar Shoaib", 78, 710, 13,
                 (Color){218, 228, 239, 255});
}

void drawDashboard()
{
    drawSidebar();
    drawHeader("Dashboard", "A quick view of your courier operations");

    int total = 0, pending = 0, transit = 0, delivered = 0;
    readDashboardCounts(total, pending, transit, delivered);

    int values[4] = {total, pending, transit, delivered};
    Color colors[4] = {navy2, copper, navy, successColor};

    const char *metricLabels[4] = {"Total Parcels", "Booked / Picked Up",
                                   "In Transit", "Delivered"};
    drawMetricCards(metricLabels, values, colors, 4, 145, 135);

    drawBoldText("Quick Actions", 290, 340, 24, navy);
    Rectangle createCard = {290, 390, 470, 145};
    Rectangle updateCard = {790, 390, 470, 145};
    drawCard(createCard);
    drawCard(updateCard);

    drawText("Create a new booking", 318, 414, 21, navy);
    drawText("Enter sender, receiver and parcel details.", 318, 450, 15, grey);
    drawText("Find and update a parcel", 818, 414, 21, navy);
    drawText("Load a record and change only what is needed.", 818, 450, 15, grey);

    Rectangle createButton = {318, 480, 170, 38};
    Rectangle updateButton = {818, 480, 170, 38};
    drawButton(createButton, "Create Parcel", copper);
    drawButton(updateButton, "Update Parcel", navy2);

    if (clicked(createButton)) currentPage = CREATE_PAGE;
    if (clicked(updateButton)) currentPage = UPDATE_PAGE;
}

void drawCreatePage()
{
    drawSidebar();
    drawHeader("Create New Parcel", "Add a booking to the parcel records");

    drawCard({280, 125, 1050, 610});
    drawBoldText("Sender and Receiver Details", 310, 150, 22, navy);
    DrawLine(310, 185, 1300, 185, borderColor);

    string *values[7] = {&senderName, &senderPhone, &receiverName,
                         &receiverPhone, &parcelWeight, &pickupAddress,
                         &deliveryAddress};
    const char *labels[7] = {"Sender name", "Sender phone", "Receiver name",
                             "Receiver phone", "Parcel weight (kg)",
                             "Pickup address", "Delivery address"};
    int limits[7] = {45, 18, 45, 18, 10, 80, 80};
    handleInputFields(createBoxes, labels, values, limits, 7, 0);

    // Show the estimated delivery price as soon as a valid weight is entered.
    Rectangle priceCard = {300, 495, 350, 52};
    DrawRectangleRounded(priceCard, 0.15f, 8, whiteColor);
    DrawRectangleRoundedLinesEx(priceCard, 0.15f, 8, 1.2f, borderColor);
    drawBoldText("Estimated Delivery Price", 315, 501, 14, navy);
    float estimatedPrice = getDeliveryChargeEstimate(parcelWeight);
    if (estimatedPrice >= 0)
    {
        char priceText[60];
        sprintf(priceText, "Rs. %.2f", estimatedPrice);
        drawBoldText(priceText, 315, 522, 18, navy2);
    }
    else
        drawText("Enter a valid parcel weight", 315, 524, 13, grey);

    Rectangle saveButton = {910, 652, 160, 40};
    Rectangle clearButton = {1090, 652, 180, 40};
    drawButton(saveButton, "Save Booking", copper);
    drawButton(clearButton, "Clear Form", grey);

    if (clicked(saveButton))
    {
        string result = addNewParcel(senderName, senderPhone, receiverName,
                                     receiverPhone, parcelWeight,
                                     pickupAddress, deliveryAddress);

        if (result.find("Success") != string::npos)
        {
            clearBookingForm();
            activeInput = -1;
            showMessage(result, successColor);
        }
        else
            showMessage(result, red);
    }

    if (clicked(clearButton))
    {
        clearBookingForm();
        activeInput = -1;
        showMessage("Booking form cleared.", grey);
    }
}

void drawUpdatePage()
{
    drawSidebar();
    drawHeader("Update Parcel", "Search for a parcel first, then choose what you want to update");

    drawCard({280, 130, 1050, 165});
    drawBoldText("Search Parcel", 310, 153, 22, navy);
    Rectangle idBox = {310, 230, 750, 44};
    Rectangle findButton = {1080, 230, 190, 44};
    Rectangle searchBoxes[1] = {idBox};
    const char *searchLabels[1] = {"Tracking ID"};
    string *searchValues[1] = {&updateID};
    int searchLimits[1] = {25};
    handleInputFields(searchBoxes, searchLabels, searchValues, searchLimits, 1, 10);
    drawButton(findButton, "Find Parcel", copper);

    if (clicked(findButton) || (activeInput == 10 && IsKeyPressed(KEY_ENTER)))
    {
        if (updateID.empty())
        {
            loadedDetails = "";
            parcelFound = false;
            editMode = 0;
            cancelMode = false;
            showMessage("Enter a tracking ID first.", red);
        }
        else
        {
            loadedDetails = findParcel(updateID);
            if (loadedDetails.find("not found") != string::npos ||
                loadedDetails.find("Not found") != string::npos ||
                loadedDetails.find("Could not open") != string::npos)
            {
                loadedDetails = "";
                parcelFound = false;
                editMode = 0;
                cancelMode = false;
                showMessage("Parcel could not be found. Check the tracking ID.", red);
            }
            else
            {
                parcelFound = true;
                editMode = 0;
                cancelMode = false;
                updateStatus = "";
                updateLocation = "";
                editReceiver = "";
                editPhone = "";
                editWeight = "";
                editAddress = "";
                showMessage("Parcel found. Choose an update option.", successColor);
            }
        }
    }

    if (!parcelFound)
        return;

    // Keep the parcel details card compact while an update form is open.
    // The larger card is only used when choosing an update action.
    drawCard({280, 305, 1050, editMode == 0 ? 300.0f : 180.0f});
    drawBoldText("Parcel Details", 310, 332, 21, navy);

    string detailLines[13];
    int detailCount = 0;
    int lineStart = 0;
    while (lineStart < (int)loadedDetails.length() && detailCount < 13)
    {
        int lineEnd = loadedDetails.find('\n', lineStart);
        if (lineEnd == (int)string::npos) lineEnd = loadedDetails.length();
        string oneLine = loadedDetails.substr(lineStart, lineEnd - lineStart);
        if (!oneLine.empty() && oneLine != "PARCEL DETAILS")
            detailLines[detailCount++] = oneLine;
        lineStart = lineEnd + 1;
    }

    for (int i = 0; i < detailCount && i < 8; i++)
    {
        int column = i % 2;
        int row = i / 2;
        int x = column == 0 ? 315 : 820;
        int y = 369 + row * 30;
        drawBoldText(detailLines[i].c_str(), x, y, 15, textColor);
    }

    if (editMode == 0)
    {
        Rectangle statusButton = {720, 622, 230, 44};
        Rectangle detailsButton = {970, 622, 280, 44};
        drawButton(statusButton, "Update Status", copper);
        drawButton(detailsButton, "Edit Parcel Details", navy2);
        if (clicked(statusButton))
        {
            cancelMode = false;
            updateStatus = "";
            updateLocation = "";
            editMode = 1;
        }
        if (clicked(detailsButton))
            editMode = 2;
        return;
    }

    drawCard({280, 500, 1050, 235});

    if (editMode == 1)
    {
        if (cancelMode)
        {
            drawBoldText("Cancel Parcel", 310, 515, 20, navy);
            drawText("The record will stay in records.txt with status Cancelled.",
                     310, 543, 15, grey);

            Rectangle backButton = {970, 667, 120, 38};
            Rectangle confirmButton = {1110, 667, 200, 38};
            drawButton(backButton, "Back", grey);
            drawButton(confirmButton, "Confirm Cancellation", copper);

            if (clicked(backButton))
            {
                cancelMode = false;
                updateStatus = "";
                activeInput = -1;
                return;
            }

            if (clicked(confirmButton))
            {
                string result = changeParcelStatus(updateID, "Cancelled", "");
                if (result.find("successfully") != string::npos)
                {
                    loadedDetails = findParcel(updateID);
                    updateStatus = "";
                    updateLocation = "";
                    cancelMode = false;
                    editMode = 0;
                    showMessage("Parcel marked Cancelled; record kept in records.txt.",
                                successColor);
                }
                else
                    showMessage(result, red);
            }
            return;
        }

        drawBoldText("Update Parcel Status", 310, 515, 20, navy);
        drawText("Select the new delivery status and optionally enter its current location.",
                 310, 543, 15, grey);

        const char *statusOptions[6] = {
            "Booked", "Picked Up", "In Transit", "Out for Delivery", "Delivered",
            "Cancelled"
        };
        Rectangle statusButtons[6];
        for (int i = 0; i < 6; i++)
        {
            statusButtons[i] = {(float)(310 + i * 155), 577, 145, 38};
            Color buttonColor = updateStatus == statusOptions[i] ? copper : navy2;
            if (i == 5 && updateStatus != statusOptions[i]) buttonColor = red;
            drawButton(statusButtons[i], statusOptions[i], buttonColor);
            if (clicked(statusButtons[i]))
            {
                activeInput = -1;
                updateStatus = statusOptions[i];
                cancelMode = (i == 5);
            }
        }

        Rectangle locationBox = {310, 655, 650, 40};
        drawInput(locationBox, "Current location (optional)", updateLocation, 16);
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            Vector2 mouse = getVirtualMousePosition();
            if (CheckCollisionPointRec(mouse, locationBox)) activeInput = 16;
            else if (!CheckCollisionPointRec(mouse, (Rectangle){310,577,920,38})) activeInput = -1;
        }
        if (activeInput == 16) typeText(updateLocation, 80);

        Rectangle saveButton = {1045, 656, 120, 38};
        Rectangle backButton = {1180, 656, 100, 38};
        drawButton(saveButton, "Save Status", copper);
        drawButton(backButton, "Back", grey);

        if (clicked(saveButton))
        {
            if (updateStatus.empty() && updateLocation.empty())
                showMessage("Select a status or enter a location first.", copper);
            else
            {
                string result = changeParcelStatus(updateID, updateStatus, updateLocation);
                if (result.find("successfully") != string::npos)
                {
                    loadedDetails = findParcel(updateID);
                    updateStatus = "";
                    updateLocation = "";
                    editMode = 0;
                    showMessage(result, successColor);
                }
                else showMessage(result, red);
            }
        }
        if (clicked(backButton))
        {
            editMode = 0;
            updateStatus = "";
            updateLocation = "";
            cancelMode = false;
            activeInput = -1;
        }
    }
    else if (editMode == 2)
    {
        drawBoldText("Edit Parcel Details", 310, 515, 20, navy);
        drawText("(Optional)", 522, 519, 14, grey);

        Rectangle editBoxes[4] = {
            {310, 565, 290, 42}, {650, 565, 290, 42},
            {990, 565, 290, 42}, {310, 640, 630, 42}
        };
        const char *editLabels[4] = {
            "Receiver name", "Receiver phone", "Weight (kg)", "Delivery address"
        };
        string *editValues[4] = {&editReceiver, &editPhone, &editWeight, &editAddress};
        int editLimits[4] = {45, 18, 10, 80};
        handleInputFields(editBoxes, editLabels, editValues, editLimits, 4, 11);

        Rectangle saveButton = {1045, 642, 120, 38};
        Rectangle backButton = {1180, 642, 100, 38};
        drawButton(saveButton, "Save Changes", copper);
        drawButton(backButton, "Back", grey);

        if (clicked(saveButton))
        {
            if (editReceiver.empty() && editPhone.empty() && editWeight.empty() && editAddress.empty())
                showMessage("Enter at least one detail to change.", copper);
            else
            {
                string result = editParcelDetails(updateID, editReceiver, editPhone,
                                                  editWeight, editAddress);
                if (result.find("updated") != string::npos)
                {
                    loadedDetails = findParcel(updateID);
                    editReceiver = ""; editPhone = ""; editWeight = ""; editAddress = "";
                    editMode = 0;
                    showMessage(result, successColor);
                }
                else showMessage(result, red);
            }
        }
        if (clicked(backButton)) { editMode = 0; activeInput = -1; }
    }
}

void drawAllParcelsPage()
{
    drawSidebar();
    drawHeader("All Parcels", "A clear list of every booking saved in the system");

    drawCard({280, 125, 1050, 570});
    drawBoldText("Parcel Records", 310, 150, 23, navy);
    drawBoldText("Tracking ID", 310, 205, 17, textColor);
    drawBoldText("Sender", 465, 205, 17, textColor);
    drawBoldText("Receiver", 635, 205, 17, textColor);
    drawBoldText("Status", 805, 205, 17, textColor);
    drawBoldText("Weight", 1010, 205, 17, textColor);
    drawBoldText("Price", 1160, 205, 17, textColor);
    DrawLine(305, 235, 1305, 235, borderColor);

    ifstream inFile("records.txt");
    string line;
    int shown = 0;
    int y = 250;
    int recordIndex = 0;
    Rectangle listArea = {300, 245, 1005, 410};
    float wheelMove = GetMouseWheelMove();
    if (CheckCollisionPointRec(getVirtualMousePosition(), listArea))
        parcelScrollOffset -= (int)(wheelMove * 2);

    int maxScroll = allParcelCount - visibleParcelRows;
    if (maxScroll < 0) maxScroll = 0;
    if (parcelScrollOffset < 0) parcelScrollOffset = 0;
    if (parcelScrollOffset > maxScroll) parcelScrollOffset = maxScroll;

    while (getline(inFile, line))
    {
        string parts[13];
        int count = 0;
        int begin = 0;
        for (int i = 0; i <= (int)line.length() && count < 13; i++)
        {
            if (i == (int)line.length() || line[i] == '|')
            {
                parts[count] = line.substr(begin, i - begin);
                count++;
                begin = i + 1;
            }
        }

        if (count >= 13)
        {
            if (recordIndex++ < parcelScrollOffset) continue;
            if (shown >= visibleParcelRows) break;

            if (shown % 2 == 0)
                DrawRectangleRounded({300, (float)y - 5, 1005, 46}, 0.12f, 6,
                                     (Color){250, 248, 243, 255});

            drawBoldText(parts[0].c_str(), 310, y + 7, 16, copper);
            drawBoldText(parts[1].c_str(), 465, y + 7, 16, textColor);
            drawBoldText(parts[3].c_str(), 635, y + 7, 16, textColor);

            Color statusColor = copper;
            if (parts[7] == "Delivered") statusColor = successColor;
            else if (parts[7] == "Cancelled") statusColor = red;
            else if (parts[7] == "In Transit" || parts[7] == "Out for Delivery")
                statusColor = navy2;
            Rectangle statusBox = {800, (float)y, 185, 32};
            DrawRectangleRounded(statusBox, 0.2f, 6, Fade(statusColor, 0.15f));
            drawBoldText(parts[7].c_str(), 810, y + 8, 15, statusColor);
            drawBoldText((parts[5] + " kg").c_str(), 1010, y + 7, 16, textColor);
            drawBoldText(("Rs. " + parts[6]).c_str(), 1160, y + 7, 16, navy);
            y += 48;
            shown++;
        }
    }
    inFile.close();

    if (shown == 0)
        drawText("No parcel records are available yet. Create a booking to get started.",
                 315, 275, 17, grey);
    else
        drawBoldText(TextFormat("Showing %d-%d of %d parcels  |  Scroll to browse",
                                parcelScrollOffset + 1,
                                parcelScrollOffset + shown, allParcelCount),
                     310, 675, 15, grey);

    if (allParcelCount > visibleParcelRows)
    {
        Rectangle track = {1310, 250, 5, 384};
        float thumbHeight = track.height * visibleParcelRows / allParcelCount;
        float thumbY = track.y + (track.height - thumbHeight) *
                       parcelScrollOffset / maxScroll;
        DrawRectangleRounded(track, 0.8f, 6, borderColor);
        DrawRectangleRounded({track.x, thumbY, track.width, thumbHeight},
                             0.8f, 6, copper);
    }

}

void drawReportPage()
{
    drawSidebar();
    drawHeader("Delivery Reports", "A quick summary of parcel progress and delivery status");

    int total = 0, pending = 0, transit = 0, delivered = 0;
    readDashboardCounts(total, pending, transit, delivered);

    drawBoldText("Delivery Overview", 290, 135, 23, navy);
    int values[4] = {total, pending, transit, delivered};
    Color colors[4] = {navy2, copper, navy, successColor};

    const char *metricLabels[4] = {"Total Parcels", "Pending Delivery",
                                   "In Transit", "Delivered"};
    drawMetricCards(metricLabels, values, colors, 4, 185, 125, true);

    drawCard({290, 345, 990, 285});
    drawBoldText("Status Breakdown", 320, 370, 21, navy);
    drawCountRow("Booked", countParcelStatus("Booked"), 325, 550, 425, navy);
    drawCountRow("Picked Up", countParcelStatus("Picked Up"), 325, 550, 465, navy);
    drawCountRow("In Transit", countParcelStatus("In Transit"), 325, 550, 505, navy);
    drawCountRow("Out for Delivery", countParcelStatus("Out for Delivery"), 325, 550, 545, navy);
    drawCountRow("Delivered", countParcelStatus("Delivered"), 780, 1000, 425, successColor);
    drawCountRow("Pending delivery", pending, 780, 1000, 465, copper);
    drawCountRow("Cancelled", countParcelStatus("Cancelled"), 780, 1000, 505, red);

}

int main()
{
    // Start in a large normal window. F11 can switch to full-screen when needed.
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "Parcel Point");
    SetWindowMinSize(1100, 620);
    if (FileExists("Logo.png"))
    {
        Image appIcon = LoadImage("Logo.png");
        if (appIcon.data != NULL)
        {
            SetWindowIcon(appIcon);
            UnloadImage(appIcon);
        }
        parcelPointMark = LoadTexture("Logo.png");
        parcelPointMarkLoaded = parcelPointMark.id != 0;
    }
    if (FileExists("C:/Windows/Fonts/arial.ttf"))
    {
        uiFont = LoadFontEx("C:/Windows/Fonts/arial.ttf", 40, 0, 0);
        customFontLoaded = true;
        SetTextureFilter(uiFont.texture, TEXTURE_FILTER_BILINEAR);
    }
    if (FileExists("C:/Windows/Fonts/arialbd.ttf"))
    {
        boldFont = LoadFontEx("C:/Windows/Fonts/arialbd.ttf", 40, 0, 0);
        boldFontLoaded = true;
        SetTextureFilter(boldFont.texture, TEXTURE_FILTER_BILINEAR);
    }
    SetTargetFPS(60);

    while (!WindowShouldClose())
    {
        if (IsKeyPressed(KEY_F11))
            ToggleFullscreen();

        BeginDrawing();
        ClearBackground(background);

        Camera2D uiCamera = {0};
        float scaleX = (float)GetScreenWidth() / screenWidth;
        float scaleY = (float)GetScreenHeight() / screenHeight;
        uiCamera.zoom = scaleX < scaleY ? scaleX : scaleY;
        uiCamera.offset.x = (GetScreenWidth() - screenWidth * uiCamera.zoom) / 2.0f;
        uiCamera.offset.y = (GetScreenHeight() - screenHeight * uiCamera.zoom) / 2.0f;
        uiCamera.target = {0, 0};
        uiCamera.rotation = 0;
        BeginMode2D(uiCamera);

        if (currentPage == LOGIN_PAGE)
        {
            drawLogin();
        }
        else if (currentPage == DASHBOARD_PAGE)
            drawDashboard();
        else if (currentPage == CREATE_PAGE)
            drawCreatePage();
        else if (currentPage == UPDATE_PAGE)
            drawUpdatePage();
        else if (currentPage == ALL_PARCELS_PAGE)
            drawAllParcelsPage();
        else if (currentPage == REPORT_PAGE)
            drawReportPage();

        if (currentPage != LOGIN_PAGE)
            drawNotice();

        EndMode2D();
        EndDrawing();
    }

    if (customFontLoaded) UnloadFont(uiFont);
    if (boldFontLoaded) UnloadFont(boldFont);
    if (parcelPointMarkLoaded) UnloadTexture(parcelPointMark);
    CloseWindow();
    return 0;
}
