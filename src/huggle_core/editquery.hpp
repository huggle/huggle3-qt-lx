//This program is free software: you can redistribute it and/or modify
//it under the terms of the GNU General Public License as published by
//the Free Software Foundation, either version 3 of the License, or
//(at your option) any later version.

//This program is distributed in the hope that it will be useful,
//but WITHOUT ANY WARRANTY; without even the implied warranty of
//MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//GNU General Public License for more details.

#ifndef EDITQUERY_H
#define EDITQUERY_H

#include "definitions.hpp"

#include <QString>
#include "apiquery.hpp"
#include "collectable_smartptr.hpp"
#include "query.hpp"

namespace Huggle
{
    class ApiQuery;
    class WikiPage;

    //! Modifications of mediawiki pages can be done using this query
    class HUGGLE_EX_CORE EditQuery : public Query
    {
        public:
            EditQuery();
            ~EditQuery() override;
            void Kill() override;
            void Process() override;
            bool IsProcessed() override;
            void Restart() override;
            //! There is nobody else to report a failed edit after this is called, so it's going to be written to system log
            void DetachCallbacks() override;
            bool Append = false;
            bool Prepend = false;
            bool InsertTargetToWatchlist = false;
            //! Page that is going to be edited
            WikiPage *Page = nullptr;
            //! Text a page will be replaced with
            QString Text;
            //! Edit summary
            QString Summary;
            //! Timestamp of the base revision (obtained through prop=revisions&rvprop=timestamp)
            //! Used to detect edit conflicts; leave unset to ignore conflicts
            QString BaseTimestamp;
            //! ID of revision that was the latest one when the text was created, unlike timestamp this detects also conflicts with your
            //! own edits. Used instead of BaseTimestamp if the wiki supports it, set both so that it works everywhere
            revid_ht BaseRevID = WIKI_UNKNOWN_REVID;
            //! Fail if the page doesn't exist, for example because it was deleted meanwhile
            bool NoCreate = false;
            unsigned int Section;
            //! Timestamp when you started editing the page
            //! when you fetched the current revision's text to begin editing it or checked the existence of the page.
            //! Used to detect edit conflicts; leave unset to ignore conflicts
            QString StartTimestamp;
            //! Whether the edit is minor or not
            bool Minor;
        private:
            static void *logFailure(Query *query);
            void editPage();
            void setError(const QString& reason);
            QString originalText = "";
            Collectable_SmartPtr<ApiQuery> qRetrieve;
            bool hasPreviousPageText = false;
            //! Api query to edit page
            Collectable_SmartPtr<ApiQuery> qEdit;
    };
}

#endif // EDITQUERY_H
