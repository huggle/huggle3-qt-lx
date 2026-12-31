//This program is free software: you can redistribute it and/or modify
//it under the terms of the GNU General Public License as published by
//the Free Software Foundation, either version 3 of the License, or
//(at your option) any later version.

//This program is distributed in the hope that it will be useful,
//but WITHOUT ANY WARRANTY; without even the implied warranty of
//MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//GNU General Public License for more details.

#ifndef WIKIPAGETAGSFORM_HPP
#define WIKIPAGETAGSFORM_HPP

#include <huggle_core/definitions.hpp>
#include <huggle_core/collectable_smartptr.hpp>

#include "hw.hpp"
#include <QCheckBox>
#include <QLineEdit>
#include <QHash>
#include <QStringList>
#include <QString>

namespace Ui
{
    class WikiPageTagsForm;
}

namespace Huggle
{
    // fwdecl
    class ApiQuery;
    class EditQuery;
    class Query;
    class WikiPage;
    //! This is a callback for query we use to read the page
    void WikiPageTagsForm_FinishRead(Query *result);
    //! This is a callback for same query, used when it fails
    void WikiPageTagsForm_FailRead(Query *result);

    //! Form used to tag page
    class HUGGLE_EX_UI WikiPageTagsForm : public HW
    {
            Q_OBJECT
        public:
            explicit WikiPageTagsForm(QWidget *parent, WikiPage *wikipage);
            ~WikiPageTagsForm();
        private slots:
            void on_pushButtonWrite_clicked();
        private:
            friend void Huggle::WikiPageTagsForm_FinishRead(Query *result);
            friend void Huggle::WikiPageTagsForm_FailRead(Query *result);
            void readFailed(const QString &reason);
            void toggleEnable(bool enable);
            void displayTags();
            void getPageContents();
            bool initializing = true;
            WikiPage *page = nullptr;
            Collectable_SmartPtr<ApiQuery> qRetrieve;
            Collectable_SmartPtr<EditQuery> qEdit;
            QHash<QString,QLineEdit*> Arguments;
            QHash<QString,QCheckBox*> CheckBoxes;
            //! Tags that were in the page when the form was loaded, these were checked for the user
            QStringList TagsInPage;
            Ui::WikiPageTagsForm *ui;
    };
}

#endif // WIKIPAGETAGSFORM_HPP
