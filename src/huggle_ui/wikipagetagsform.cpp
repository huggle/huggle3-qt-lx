//This program is free software: you can redistribute it and/or modify
//it under the terms of the GNU General Public License as published by
//the Free Software Foundation, either version 3 of the License, or
//(at your option) any later version.

//This program is distributed in the hope that it will be useful,
//but WITHOUT ANY WARRANTY; without even the implied warranty of
//MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//GNU General Public License for more details.

#include "wikipagetagsform.hpp"
#include <QMessageBox>
#include <huggle_core/apiquery.hpp>
#include <huggle_core/editquery.hpp>
#include <huggle_core/configuration.hpp>
#include <huggle_core/exception.hpp>
#include <huggle_core/syslog.hpp>
#include <huggle_core/generic.hpp>
#include <huggle_core/querypool.hpp>
#include <huggle_core/localization.hpp>
#include <huggle_core/wikisite.hpp>
#include <huggle_core/wikiedit.hpp>
#include <huggle_core/wikipage.hpp>
#include <huggle_core/wikiutil.hpp>
#include "uigeneric.hpp"
#include "ui_wikipagetagsform.h"

using namespace Huggle;
WikiPageTagsForm::WikiPageTagsForm(QWidget *parent, WikiPage *wikipage) : HW("wptf", this, parent),  ui(new Ui::WikiPageTagsForm)
{
    this->ui->setupUi(this);
    QStringList header;
    header << "" << _l("tag-tags") << _l("tag-parameter") << _l("description");
    this->ui->tableWidgetTags->setColumnCount(4);
    this->ui->tableWidgetTags->setHorizontalHeaderLabels(header);
    this->ui->checkBoxTagsAtBottom->setText(_l("tag-insertatend"));
    this->ui->tableWidgetTags->verticalHeader()->setVisible(false);
    this->ui->tableWidgetTags->horizontalHeader()->setSelectionBehavior(QAbstractItemView::SelectRows);
    this->ui->tableWidgetTags->setEditTriggers(QAbstractItemView::NoEditTriggers);
    this->ui->tableWidgetTags->setShowGrid(false);
    this->RestoreWindow();
    if (wikipage == nullptr)
        throw new Huggle::NullPointerException("WikiPage *wikipage", BOOST_CURRENT_FUNCTION);
    // we copy the page now
    this->page = new WikiPage(wikipage);
    this->setWindowTitle(_l("tag-title", page->PageName));
    this->ui->checkBoxGroupTags->setText(_l("wikipagetagsform-group", this->page->GetSite()->ProjectConfig->GroupTag));

    // Check if page has content, if not retrieve it
    if (this->page->HasContent())
        this->displayTags();
    else
        this->getPageContents();
}

WikiPageTagsForm::~WikiPageTagsForm()
{
    // These may be still running
    if (this->qRetrieve != nullptr)
        this->qRetrieve->DetachCallbacks();
    if (this->qEdit != nullptr)
        this->qEdit->DetachCallbacks();
    delete this->page;
    delete this->ui;
}

static void Finish(Query *result)
{
    ((WikiPageTagsForm*)result->CallbackOwner)->close();
    result->UnregisterConsumer(HUGGLECONSUMER_CALLBACK);
}

static void Fail(Query *result)
{
    QMessageBox mb;
    mb.setWindowTitle(_l("page-tag-fail"));
    mb.setText(_l("page-tag-error", result->GetFailureReason()));
    mb.exec();
    result->UnregisterConsumer(HUGGLECONSUMER_CALLBACK);
}

// This function will remove a tag from page text, it's case
// insensitive and it removes even tags with parameters
static QString ClearTag(QString tag, QString value)
{
    QString temp = value.toUpper();
    QString up = tag.toUpper();
    if (temp.contains("{{" + up))
    {
        int start = temp.indexOf("{{" + up);
        if (!value.mid(start).contains("}}"))
        {
            // this means that there is some syntax error in page, which is not our problem
            // we just skip that broken tag
            return value;
        }
        int end = value.indexOf("}}", start) + 2;
        // if the tag was alone on its line we should remove the newline as well
        if ((start == 0 || value.at(start - 1) == QChar('\n')) && value.size() > end && value.at(end) == QChar('\n'))
            end++;

        value.remove(start, end - start);
    }
    return value;
}

void Huggle::WikiPageTagsForm_FinishRead(Query *result)
{
    ApiQuery *retrieve = (ApiQuery*)result;
    WikiPageTagsForm *form = (WikiPageTagsForm *)result->CallbackOwner;
    bool failed = false;
    QString t_;
    QString text = WikiUtil::EvaluateWikiPageContents(retrieve, &failed, &t_);
    if (failed)
    {
        form->readFailed(text);
        result->UnregisterConsumer(HUGGLECONSUMER_CALLBACK);
        return;
    }
    if (form->initializing)
    {
        // We are just loading the form now
        form->page->SetContent(text);
        form->displayTags();
        form->toggleEnable(true);
        result->UnregisterConsumer(HUGGLECONSUMER_CALLBACK);
        HUGGLE_DEBUG1("Successfully got content for " + form->page->PageName);
        return;
    }
    int selected_tags_count = 0;
    QString grouped;
    result->UnregisterConsumer(HUGGLECONSUMER_CALLBACK);
    for (int i = 0; i < form->ui->tableWidgetTags->rowCount(); i++)
    {
        if (form->CheckBoxes[form->page->GetSite()->GetProjectConfig()->Tags.at(i)]->isChecked())
        {
            selected_tags_count++;
        }
    }
    bool multiple_tags_selected = selected_tags_count > 1;
    bool grouping_wanted = form->ui->checkBoxGroupTags->isChecked() && multiple_tags_selected;
    bool place_to_top = !form->ui->checkBoxTagsAtBottom->isChecked();

    // In case user wants to group all newly added tags into one, we prepare it
    if (grouping_wanted)
    {
        grouped = "{{" + retrieve->GetSite()->ProjectConfig->GroupTag + "|";
    }
    int current_row = 0;
    while (current_row < form->ui->tableWidgetTags->rowCount())
    {
        if (form->page->GetSite()->GetProjectConfig()->Tags.count() > current_row && form->Arguments.count() > current_row && form->CheckBoxes.count() > current_row)
        {
            QString tag = form->page->GetSite()->GetProjectConfig()->Tags.at(current_row);
            if (!form->CheckBoxes.contains(tag))
                throw new Huggle::Exception("No such a tag in hash table", BOOST_CURRENT_FUNCTION);
            if (form->CheckBoxes[tag]->isChecked())
            {
                if (!form->Arguments.contains(tag))
                    throw new Huggle::Exception("No such a tag in hash table", BOOST_CURRENT_FUNCTION);
                QString key = "{{" + form->page->GetSite()->GetProjectConfig()->Tags.at(current_row) + "}}";
                if (form->page->GetSite()->GetProjectConfig()->TagsArgs.contains(tag) && !form->page->GetSite()->GetProjectConfig()->TagsArgs[tag].isEmpty())
                {
                    if (form->Arguments[tag]->text() == form->page->GetSite()->GetProjectConfig()->TagsArgs[tag])
                    {
                        UiGeneric::pMessageBox(form, "Error", "This tag requires a parameter, but you didn't provide any for it: " + tag);
                        return;
                    }
                    key = "{{" + tag + "|" + form->Arguments[tag]->text() + "}}";
                }
                if (!text.contains(key))
                {
                    // in case there is a different version of this tag in text, we need to remove it first
                    text = ClearTag(tag, text);
                    if (grouping_wanted)
                    {
                        grouped += "\n" + key;
                    }
                    else
                    {
                        if (place_to_top)
                            text = key + "\n" + text;
                        else
                            text += "\n" + key;
                    }
                }
            }
            else
            {
                text = ClearTag(tag, text);
            }
        }
        current_row++;
    }
    if (grouping_wanted)
    {
        grouped += "\n}}\n";
        text = grouped + text;
    }
    form->qEdit = WikiUtil::EditPage(form->page, text, Configuration::HuggleConfiguration->GenerateSuffix(
                                                           form->page->GetSite()->GetProjectConfig()->TaggingSummary,
                                                           form->page->GetSite()->GetProjectConfig()),
                                     true, t_);
    form->qEdit->FailureCallback = (Callback)Fail;
    form->qEdit->SuccessCallback = (Callback)Finish;
    form->qEdit->CallbackOwner = form;
    QueryPool::HugglePool->AppendQuery(form->qEdit);
}

void Huggle::WikiPageTagsForm_FailRead(Query *result)
{
    ((WikiPageTagsForm*)result->CallbackOwner)->readFailed(result->GetFailureReason());
    result->UnregisterConsumer(HUGGLECONSUMER_CALLBACK);
}

void Huggle::WikiPageTagsForm::on_pushButtonWrite_clicked()
{
    this->getPageContents();
}

void WikiPageTagsForm::toggleEnable(bool enable)
{
    this->ui->pushButtonWrite->setEnabled(enable);
    this->ui->checkBoxTagsAtBottom->setEnabled(enable);
    this->ui->tableWidgetTags->setEnabled(enable);
    this->ui->checkBoxGroupTags->setEnabled(enable);
}

void WikiPageTagsForm::readFailed(const QString &reason)
{
    UiGeneric::MessageBox(_l("page-tag-fail"), _l("page-tag-error", reason), MessageBoxStyleError, true, this);
    // Let the user try it again
    this->toggleEnable(true);
}

void WikiPageTagsForm::displayTags()
{
    QStringList keys = this->page->GetSite()->GetProjectConfig()->Tags;
    int rx = 0;
    foreach (QString item, keys)
    {
        QString key = item;
        QString description = _l("page-tag-nodescription");
        if (this->page->GetSite()->GetProjectConfig()->TagsDesc.contains(key))
            description = this->page->GetSite()->GetProjectConfig()->TagsDesc[key];
        this->ui->tableWidgetTags->insertRow(rx);
        QCheckBox *Item = new QCheckBox(this);
        if (this->page->Contents.toLower().contains("{{" + key.toLower()))
            Item->setChecked(true);
        if (this->CheckBoxes.contains(key) || this->Arguments.contains(key))
            throw new Huggle::Exception("Tag \""+ key.toLower() + "\" is already in hash list, please check in the config page that it's not duplicated", BOOST_CURRENT_FUNCTION);
        this->CheckBoxes.insert(key, Item);
        QLineEdit *line = new QLineEdit(this);
        this->Arguments.insert(key, line);
        if (this->page->GetSite()->GetProjectConfig()->TagsArgs.contains(key) && !this->page->GetSite()->GetProjectConfig()->TagsArgs[key].isEmpty())
        {
            line->setText(this->page->GetSite()->GetProjectConfig()->TagsArgs[key]);
        }
        else
        {
            line->setText(_l("page-tag-noparameters"));
            line->setEnabled(false);
        }
        this->ui->tableWidgetTags->setCellWidget(rx, 0, Item);
        this->ui->tableWidgetTags->setItem(rx, 1, new QTableWidgetItem("{{" + key + "}}"));
        this->ui->tableWidgetTags->setCellWidget(rx, 2, line);
        this->ui->tableWidgetTags->setItem(rx, 3, new QTableWidgetItem(description));
        rx++;
    }
    // We finished loading this form
    this->initializing = false;
    this->ui->tableWidgetTags->resizeColumnsToContents();
    this->ui->tableWidgetTags->resizeRowsToContents();
}

void WikiPageTagsForm::getPageContents()
{
    // Disable UI until we get the contents of page
    this->toggleEnable(false);
    this->qRetrieve = WikiUtil::RetrieveWikiPageContents(this->page);
    this->qRetrieve->FailureCallback = (Callback)Huggle::WikiPageTagsForm_FailRead;
    this->qRetrieve->CallbackOwner = this;
    this->qRetrieve->SuccessCallback = (Callback)Huggle::WikiPageTagsForm_FinishRead;
    QueryPool::HugglePool->AppendQuery(this->qRetrieve);
    this->qRetrieve->Process();
}
