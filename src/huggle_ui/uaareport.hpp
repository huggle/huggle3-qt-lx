//This program is free software: you can redistribute it and/or modify
//it under the terms of the GNU General Public License as published by
//the Free Software Foundation, either version 3 of the License, or
//(at your option) any later version.

//This program is distributed in the hope that it will be useful,
//but WITHOUT ANY WARRANTY; without even the implied warranty of
//MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//GNU General Public License for more details.

#ifndef UAAREPORT_H
#define UAAREPORT_H

#include <huggle_core/definitions.hpp>

#include "hw.hpp"
#include <QString>
#include <QTimer>
#include <huggle_core/apiquery.hpp>
#include <huggle_core/collectable_smartptr.hpp>
#include <huggle_core/editquery.hpp>

namespace Ui
{
    class UAAReport;
}

namespace Huggle
{
    class WikiUser;
    class WikiPage;
    class ApiQuery;
    //! Form to report users to UAA
    class HUGGLE_EX_UI UAAReport : public HW
    {
            Q_OBJECT
        public:
            explicit UAAReport(QWidget *parent = nullptr);
            ~UAAReport();
            //! I don't have much of a clue why this is here lol, but I know the dialog can't be initialised from mainwindow without this
            // Who are you? It's there because we must somehow set user to this class I guess --Petrb
            void SetUserForUAA(WikiUser *user);
            //! Called when the form is closed in any way, cancels the report unless it was already sent
            void reject() override;
        private slots:
            void on_btnReport_clicked();
            void on_btnCancel_clicked();
            void on_btnCheck_clicked();
            void onTick();
            void onStartOfSearch();
        private:
            //! Function to decide what we are reporting
            void whatToReport();
            //! Check if user is reported
            bool checkIfReported();
            //! Get page contents (reason for this is above)
            void getPageContents();
            //! Function to that allows us to properly insert what we need to insert
            bool insertUsername();
            //! Check if the edit that adds the report was finished and show the result
            void checkReportSaved();
            //! Enable or disable everything that is used to create a report
            void setFormEnabled(bool enabled);
            //! Message box, if anything fails
            void failed(QString reason);
            Ui::UAAReport *ui;
            WikiUser *User;
            //! Whole contents of UAA page
            QString reportPageContents;
            //! String that represents what is in the line edit
            QString OptionalReason;
            //! Reason for report
            QString UAAReportReason;
            //! Pointer to WikiUser
            WikiPage *page;
            //! Pointer to get UAA contents (we don't want replace the page with our content, do we?)
            Collectable_SmartPtr<ApiQuery> qUAApage;
            //! Edit that adds the report to UAA page
            Collectable_SmartPtr<EditQuery> qUAAEdit;
            //! Timer pointer that allows us to do magical things
            QTimer *Timer;
            //! Timer that does other magical things
            QTimer *TimerCheck;
            //! Pointer that also gets UAA contents; this time it is used for checking if a user is reported or not
            Collectable_SmartPtr<ApiQuery> qCheckUAAUser;
    };
}

#endif // UAAREPORT_H
