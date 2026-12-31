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
    result->UnregisterConsumer(HUGGLECONSUMER_CALLBACK);
    // Tags that need to be inserted to the page
    QStringList new_tags;
    int current_row = 0;
    while (current_row < form->ui->tableWidgetTags->rowCount())
    {
        if (form->page->GetSite()->GetProjectConfig()->Tags.count() > current_row && form->Arguments.count() > current_row && form->CheckBoxes.count() > current_row)
        {
            QString tag = form->page->GetSite()->GetProjectConfig()->Tags.at(current_row);
            if (!form->CheckBoxes.contains(tag))
                throw new Huggle::Exception("No such a tag in hash table", BOOST_CURRENT_FUNCTION);
            if (!form->Arguments.contains(tag))
                throw new Huggle::Exception("No such a tag in hash table", BOOST_CURRENT_FUNCTION);
            bool was_checked = form->TagsInPage.contains(tag);
            if (form->CheckBoxes[tag]->isChecked())
            {
                QString placeholder = form->page->GetSite()->GetProjectConfig()->TagsArgs.value(tag);
                bool has_parameter = !placeholder.isEmpty() && form->Arguments[tag]->text() != placeholder;
                QString key = "{{" + tag + "}}";
                if (has_parameter)
                    key = "{{" + tag + "|" + form->Arguments[tag]->text() + "}}";
                // A tag that is already in the page stays as it is, unless user provided a new parameter for it
                bool keep = !has_parameter && (was_checked || WikiUtil::ContainsTemplate(text, tag));
                if (!keep && !placeholder.isEmpty() && !has_parameter)
                {
                    UiGeneric::pMessageBox(form, "Error", "This tag requires a parameter, but you didn't provide any for it: " + tag);
                    return;
                }
                if (!keep && !text.contains(key))
                {
                    // in case there is a different version of this tag in text, we need to remove it first
                    text = WikiUtil::RemoveTemplate(text, tag);
                    new_tags << key;
                }
            }
            else if (was_checked)
            {
                text = WikiUtil::RemoveTemplate(text, tag);
            }
        }
        current_row++;
    }
    if (form->ui->checkBoxGroupTags->isChecked() && new_tags.count() > 1)
    {
        // User wants to group all newly added tags into one
        text = "{{" + retrieve->GetSite()->ProjectConfig->GroupTag + "|\n" + new_tags.join("\n") + "\n}}\n" + text;
    }
    else
    {
        foreach (QString key, new_tags)
        {
            if (form->ui->checkBoxTagsAtBottom->isChecked())
                text += "\n" + key;
            else
                text = key + "\n" + text;
        }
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
        if (WikiUtil::ContainsTemplate(this->page->Contents, key))
        {
            Item->setChecked(true);
            this->TagsInPage.append(key);
        }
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
