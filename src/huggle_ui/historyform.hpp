//This program is free software: you can redistribute it and/or modify
//it under the terms of the GNU General Public License as published by
//the Free Software Foundation, either version 3 of the License, or
//(at your option) any later version.

//This program is distributed in the hope that it will be useful,
//but WITHOUT ANY WARRANTY; without even the implied warranty of
//MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//GNU General Public License for more details.

#ifndef HISTORYFORM_H
#define HISTORYFORM_H

#include <huggle_core/definitions.hpp>

#include <QDockWidget>
#include <huggle_core/apiquery.hpp>
#include <huggle_core/edittype.hpp>
#include <huggle_core/mediawikiobject.hpp>
#include <huggle_core/wikiedit.hpp>
#include <huggle_core/collectable_smartptr.hpp>

namespace Ui
{
    class HistoryForm;
}

class QTimer;
namespace Huggle
{
    class ApiQuery;
    class WikiEdit;

    //! This is a helper class that can be used to store history items

    //! It contains some meta information about page history that can be shared with
    //! other classes that needs to use it. It exists so that we don't need to
    //! download a page history multiple times.
    class HUGGLE_EX_UI WikiPageHistoryItem : public MediaWikiObject
    {
        public:
            WikiPageHistoryItem(WikiSite *site);
            //! Name of a page that we have this history item for
            QString Name;
            QString RevID;
            QString Summary = "No summary";
            QString Date = "<Unknown>";
            QString Size = "<Unknown>";
            QString User = "<Unknown>";
            bool IsCurrent = false;
            EditType Type = EditType_Normal;
    };

    //! This is a small gadget that is displayed on top of main window

    //! It can be used to retrieve a history of currently displayed page
    class HistoryForm : public QDockWidget
    {
            Q_OBJECT
        public:
            explicit HistoryForm(QWidget *parent = nullptr);
            ~HistoryForm();
            void GetEdit(revid_ht revid, QString prev, int row, QString html, bool turtlemode = false);
            void GetEdit(revid_ht revid, QString prev, QString user, QString html, bool turtlemode = false);
            void Read();
            void Update(WikiEdit *edit);
            QList<WikiPageHistoryItem*> Items;

        private slots:
            void onTick01();
            void on_pushButton_clicked();
            void on_tableWidget_itemSelectionChanged();

        private:
            void Clear();
            void Display(int row, QString html, bool turtlemode = false);
            //! Make the selected row bold
            void MakeSelectedRowBold();
            bool RetrievingEdit;
            bool IgnoreSelectionChanges = false;
            Ui::HistoryForm *ui;
            Collectable_SmartPtr<WikiEdit> CurrentEdit;
            Collectable_SmartPtr<ApiQuery> query;
            int PreviouslySelectedRow;
            int SelectedRow;
            bool toolTipVisible = false;
            Collectable_SmartPtr<WikiEdit> RetrievedEdit;
            //! This timer is used to check a query status
            QTimer *t1 = nullptr;
    };
}

#endif // HISTORYFORM_H

