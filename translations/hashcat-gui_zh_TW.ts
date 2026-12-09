<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="zh_TW" sourcelanguage="en">
<context>
    <name>AboutDialog</name>
    <message>
        <source>About</source>
        <translation>關於</translation>
    </message>
    <message>
        <source>Graphical user interface for hashcat, the password recovery utility</source>
        <translation>密碼復原工具 hashcat 的圖形使用者介面</translation>
    </message>
    <message>
        <source>Version information</source>
        <translation>版本資訊</translation>
    </message>
    <message>
        <source>Unknown</source>
        <translation>未知</translation>
    </message>
    <message>
        <source>Updates</source>
        <translation>更新</translation>
    </message>
    <message>
        <source>Checking for updates…</source>
        <translation>正在檢查更新…</translation>
    </message>
    <message>
        <source>Update check progress</source>
        <translation>更新檢查進度</translation>
    </message>
    <message>
        <source>Ask GitHub whether a newer release is available.</source>
        <translation>詢問 GitHub 是否有較新版本。</translation>
    </message>
    <message>
        <source>Check for &amp;updates</source>
        <translation>檢查更新(&amp;U)</translation>
    </message>
    <message>
        <source>Copy the application, toolkit, system and hashcat versions to the clipboard.</source>
        <translation>將應用程式、工具組、系統和 hashcat 的版本複製到剪貼簿。</translation>
    </message>
    <message>
        <source>Copy &amp;details</source>
        <translation>複製詳細資料(&amp;D)</translation>
    </message>
    <message>
        <source>System information</source>
        <translation>系統資訊</translation>
    </message>
    <message>
        <source>Operating system</source>
        <translation>作業系統</translation>
    </message>
    <message>
        <source>Links</source>
        <translation>連結</translation>
    </message>
    <message>
        <source>License</source>
        <translation>授權</translation>
    </message>
    <message>
        <source>Copied to the clipboard</source>
        <translation>已複製到剪貼簿</translation>
    </message>
    <message>
        <source>Project page</source>
        <translation>專案頁面</translation>
    </message>
    <message>
        <source>Report an issue</source>
        <translation>回報問題</translation>
    </message>
    <message>
        <source>hashcat</source>
        <translation>hashcat</translation>
    </message>
    <message>
        <source>hashcat FAQ</source>
        <translation>hashcat 常見問題</translation>
    </message>
    <message>
        <source>hashcat-gui is licensed under the %1.</source>
        <translation>hashcat-gui 採用 %1 授權。</translation>
    </message>
    <message>
        <source>GNU GPL v3.0 or later</source>
        <translation>GNU GPL v3.0 或更新版本</translation>
    </message>
    <message>
        <source>Not configured</source>
        <translation>未設定</translation>
    </message>
    <message>
        <source>The configured hashcat executable is not found.</source>
        <translation>找不到已設定的 hashcat 可執行檔。</translation>
    </message>
    <message>
        <source>Error: %1</source>
        <translation>錯誤：%1</translation>
    </message>
    <message>
        <source>A newer version is available: %1.</source>
        <translation>有較新的版本可用：%1。</translation>
    </message>
    <message>
        <source>Release page</source>
        <translation>發行頁面</translation>
    </message>
    <message>
        <source>No updates available.</source>
        <translation>沒有可用的更新。</translation>
    </message>
    <message>
        <source>Could not check for updates.</source>
        <translation>無法檢查更新。</translation>
    </message>
    <message>
        <source>Could not check for updates: %1</source>
        <translation>無法檢查更新：%1</translation>
    </message>
</context>
<context>
    <name>AttackModeView</name>
    <message>
        <source>Straight</source>
        <translation>字典</translation>
    </message>
    <message>
        <source>Combination</source>
        <translation>組合</translation>
    </message>
    <message>
        <source>Brute-force</source>
        <translation>暴力破解</translation>
    </message>
    <message>
        <source>PCFG</source>
        <translation>PCFG</translation>
    </message>
    <message>
        <source>Table</source>
        <translation>表格</translation>
    </message>
    <message>
        <source>Hybrid Wordlist + Mask</source>
        <translation>混合：字典 + 遮罩</translation>
    </message>
    <message>
        <source>Hybrid Mask + Wordlist</source>
        <translation>混合：遮罩 + 字典</translation>
    </message>
    <message>
        <source>Generic (feed)</source>
        <translation>通用（feed）</translation>
    </message>
    <message>
        <source>Association</source>
        <translation>關聯</translation>
    </message>
    <message>
        <source>PRINCE</source>
        <translation>PRINCE</translation>
    </message>
    <message>
        <source>Hybrid (mask + ?w/?q)</source>
        <translation>混合（遮罩 + ?w/?q）</translation>
    </message>
    <message>
        <source>Token Mask</source>
        <translation>Token 遮罩</translation>
    </message>
    <message>
        <source>This mode needs at least one wordlist.</source>
        <translation>此模式需要至少一個字典。</translation>
    </message>
    <message>
        <source>This mode needs exactly 2 wordlists (left, right); the right one must be a file.</source>
        <translation>此模式需要恰好 2 個字典（左、右）；右側的字典必須是檔案。</translation>
    </message>
    <message>
        <source>This mode needs exactly one wordlist file; it builds chains of its words.</source>
        <translation>此模式需要恰好一個字典檔案；它會將字典中的單字串成鏈。</translation>
    </message>
    <message>
        <source>This mode needs a mask with exactly one ?w; a ?q after ?w names a second wordlist, which must be a file.</source>
        <translation>此模式需要恰好包含一個 ?w 的遮罩；?w 之後的 ?q 會指定第二個字典，該字典必須是檔案。</translation>
    </message>
    <message>
        <source>This mode needs a mask whose ?1–?4 charsets hold whole tokens (a file of tokens or an inline set).</source>
        <translation>此模式需要一個遮罩，其 ?1–?4 字元集以完整 token 為單位（token 檔案或內嵌字元集）。</translation>
    </message>
    <message>
        <source>This mode needs a mask.</source>
        <translation>此模式需要一個遮罩。</translation>
    </message>
    <message>
        <source>This mode runs hashcat’s bundled default-passwords ruleset; name one or more to use your own.</source>
        <translation>此模式會執行 hashcat 內建的 default-passwords 規則集；請指定一個或多個規則集以使用您自己的。</translation>
    </message>
    <message>
        <source>This mode needs one wordlist and at least one table.</source>
        <translation>此模式需要一個字典和至少一個表格。</translation>
    </message>
    <message>
        <source>This mode needs a wordlist and a mask.</source>
        <translation>此模式需要一個字典和一個遮罩。</translation>
    </message>
    <message>
        <source>This mode needs a wordlist and a mask; the wordlist must be a file unless -O or rules are used.</source>
        <translation>此模式需要一個字典和一個遮罩；除非使用 -O 或規則，否則字典必須是檔案。</translation>
    </message>
    <message>
        <source>This mode needs a feed. Arguments depend on the feed: random and stdin need none, wordlist needs a path.</source>
        <translation>此模式需要一個 feed。參數取決於 feed：random 和 stdin 不需要參數，wordlist 需要一個路徑。</translation>
    </message>
    <message>
        <source>This mode needs at most one wordlist. Without one the words come from the hash file and the settings line can bound the run; with one the two files are paired by line.</source>
        <translation>此模式最多需要一個字典。沒有字典時，單字來自雜湊檔案，設定列可以限定執行範圍；有字典時，兩個檔案將逐行配對。</translation>
    </message>
</context>
<context>
    <name>BackendInfoDialog</name>
    <message>
        <source>Backend information</source>
        <translation>後端資訊</translation>
    </message>
    <message>
        <source>The backend information hashcat reported.</source>
        <translation>hashcat 回報的後端資訊。</translation>
    </message>
    <message>
        <source>Query hashcat again for backend information.</source>
        <translation>再次向 hashcat 查詢後端資訊。</translation>
    </message>
    <message>
        <source>&amp;Refresh</source>
        <translation>重新整理(&amp;R)</translation>
    </message>
    <message>
        <source>Stop the running query.</source>
        <translation>停止正在執行的查詢。</translation>
    </message>
    <message>
        <source>Copy the backend information to the clipboard.</source>
        <translation>將後端資訊複製到剪貼簿。</translation>
    </message>
    <message>
        <source>&amp;Copy</source>
        <translation>複製(&amp;C)</translation>
    </message>
    <message>
        <source>Close the dialog.</source>
        <translation>關閉對話框。</translation>
    </message>
    <message>
        <source>Cl&amp;ose</source>
        <translation>關閉(&amp;O)</translation>
    </message>
    <message>
        <source>No hashcat executable is configured. Set one in Settings.</source>
        <translation>尚未設定 hashcat 可執行檔。請在設定中指定。</translation>
    </message>
    <message>
        <source>The configured hashcat executable is not found:
%1</source>
        <translation>找不到已設定的 hashcat 可執行檔：
%1</translation>
    </message>
    <message>
        <source>Reading backend information…</source>
        <translation>正在讀取後端資訊…</translation>
    </message>
    <message>
        <source>Backend query canceled.</source>
        <translation>後端查詢已取消。</translation>
    </message>
    <message>
        <source>Actions</source>
        <translation>動作</translation>
    </message>
    <message>
        <source>&amp;Stop</source>
        <translation>停止(&amp;S)</translation>
    </message>
    <message>
        <source>hashcat timed out while reading backend information.</source>
        <translation>hashcat 讀取後端資訊時逾時。</translation>
    </message>
    <message>
        <source>hashcat returned more output than expected.</source>
        <translation>hashcat 傳回的輸出超出預期。</translation>
    </message>
    <message>
        <source>hashcat could not read backend information.</source>
        <translation>hashcat 無法讀取後端資訊。</translation>
    </message>
    <message>
        <source>hashcat could not read backend information:
%1</source>
        <translation>hashcat 無法讀取後端資訊：
%1</translation>
    </message>
    <message>
        <source>Backend information reported by hashcat.</source>
        <translation>hashcat 回報的後端資訊。</translation>
    </message>
</context>
<context>
    <name>ExampleSession</name>
    <message>
        <source>Could not create the example directory “%1”.</source>
        <translation>無法建立範例目錄「%1」。</translation>
    </message>
    <message>
        <source>Could not read the bundled file “%1”: %2</source>
        <translation>無法讀取內建檔案「%1」：%2</translation>
    </message>
    <message>
        <source>Could not write “%1”: %2</source>
        <translation>無法寫入「%1」：%2</translation>
    </message>
</context>
<context>
    <name>HashTypeController</name>
    <message>
        <source>Updating…</source>
        <translation>正在更新…</translation>
    </message>
    <message>
        <source>Session warning</source>
        <translation>工作階段警告</translation>
    </message>
    <message>
        <source>Hash type changed</source>
        <translation>雜湊類型已變更</translation>
    </message>
    <message>
        <source>The hash types could not be refreshed; showing the previous list.</source>
        <translation>無法重新整理雜湊類型；顯示的是先前的清單。</translation>
    </message>
    <message>
        <source>The hash types could not be loaded. Check the hashcat path in Settings.</source>
        <translation>無法載入雜湊類型。請在設定中檢查 hashcat 路徑。</translation>
    </message>
    <message>
        <source>Failed to obtain supported hash types.
Error: %1</source>
        <translation>無法取得支援的雜湊類型。
錯誤：%1</translation>
    </message>
    <message>
        <source>

This can be caused by Windows Defender or other antivirus software. See the &lt;a href=&quot;%1&quot;&gt;FAQ entry&lt;/a&gt; for a remedy.</source>
        <translation>

這可能是由 Windows Defender 或其他防毒軟體所造成的。解決方法請參閱 &lt;a href=&quot;%1&quot;&gt;常見問題項目&lt;/a&gt;。</translation>
    </message>
    <message>
        <source>Failed to load hash types</source>
        <translation>無法載入雜湊類型</translation>
    </message>
    <message>
        <source>Set the hashcat path under %1 → %2 to load the available hash types.</source>
        <translation>請在 %1 → %2 中設定 hashcat 路徑，以載入可用的雜湊類型。</translation>
    </message>
    <message>
        <source>The configured hashcat executable is not found: %1</source>
        <translation>找不到已設定的 hashcat 可執行檔：%1</translation>
    </message>
    <message>
        <source>Auto-detect</source>
        <translation>自動偵測</translation>
    </message>
    <message>
        <source>The session names the hash type %1, which this hashcat version does not support.</source>
        <translation>工作階段指定了雜湊類型 %1，但此版本的 hashcat 不支援該類型。</translation>
    </message>
    <message>
        <source>The session names the hash type %1, which this hashcat version does not support. Auto-detect was selected.</source>
        <translation>工作階段指定了雜湊類型 %1，但此版本的 hashcat 不支援該類型。已選擇「自動偵測」。</translation>
    </message>
    <message>
        <source>The selected hash type %1 is not offered by this hashcat version. Auto-detect was selected.</source>
        <translation>此版本的 hashcat 未提供所選的雜湊類型 %1。已選擇「自動偵測」。</translation>
    </message>
</context>
<context>
    <name>HashTypeLoader</name>
    <message>
        <source>hashcat returned more output than expected.</source>
        <translation>hashcat 傳回的輸出超出預期。</translation>
    </message>
</context>
<context>
    <name>HashcatInfoParser</name>
    <message>
        <source>Invalid JSON returned from hashcat.</source>
        <translation>hashcat 傳回了無效的 JSON。</translation>
    </message>
    <message>
        <source>hashcat did not report any hash types.</source>
        <translation>hashcat 未回報任何雜湊類型。</translation>
    </message>
</context>
<context>
    <name>HashcatRunner</name>
    <message>
        <source>The hashcat path is not configured.</source>
        <translation>尚未設定 hashcat 的路徑。</translation>
    </message>
    <message>
        <source>Failed to start hashcat
%1</source>
        <translation>無法啟動 hashcat
%1</translation>
    </message>
    <message>
        <source>hashcat timed out
%1</source>
        <translation>hashcat 逾時
%1</translation>
    </message>
    <message>
        <source>hashcat failed to run
%1</source>
        <translation>hashcat 執行失敗
%1</translation>
    </message>
</context>
<context>
    <name>HashcatVersionProbe</name>
    <message>
        <source>hashcat returned more output than expected.</source>
        <translation>hashcat 傳回的輸出超出預期。</translation>
    </message>
</context>
<context>
    <name>IdentifyDialog</name>
    <message>
        <source>Identify hash</source>
        <translation>識別雜湊</translation>
    </message>
    <message>
        <source>&amp;Hash or hash file:</source>
        <translation>雜湊或雜湊檔案(&amp;H)：</translation>
    </message>
    <message>
        <source>Paste a hash or select a hash file to identify.</source>
        <translation>貼上雜湊或選擇雜湊檔案以進行識別。</translation>
    </message>
    <message>
        <source>Paste a hash or select a hash file</source>
        <translation>貼上雜湊或選擇雜湊檔案</translation>
    </message>
    <message>
        <source>Choose a hash file.</source>
        <translation>選擇一個雜湊檔案。</translation>
    </message>
    <message>
        <source>&amp;Browse…</source>
        <translation>瀏覽(&amp;B)…</translation>
    </message>
    <message>
        <source>Identify the hash type of the entered hash.</source>
        <translation>識別所輸入雜湊的雜湊類型。</translation>
    </message>
    <message>
        <source>&amp;Identify</source>
        <translation>識別(&amp;I)</translation>
    </message>
    <message>
        <source>Paste a hash or choose a hash file, then select Identify.</source>
        <translation>貼上雜湊或選擇雜湊檔案，然後選取「識別」。</translation>
    </message>
    <message>
        <source>Identification progress</source>
        <translation>識別進度</translation>
    </message>
    <message>
        <source>Elapsed time</source>
        <translation>已使用時間</translation>
    </message>
    <message>
        <source>Matching hash types; select one and apply it to the attack.</source>
        <translation>符合的雜湊類型；選擇一個並套用到攻擊。</translation>
    </message>
    <message>
        <source>Mode</source>
        <translation>模式</translation>
    </message>
    <message>
        <source>Name</source>
        <translation>名稱</translation>
    </message>
    <message>
        <source>Category</source>
        <translation>類別</translation>
    </message>
    <message>
        <source>Use the selected hash type in the attack.</source>
        <translation>在攻擊中使用所選的雜湊類型。</translation>
    </message>
    <message>
        <source>Stop the running identification.</source>
        <translation>停止正在執行的識別。</translation>
    </message>
    <message>
        <source>Close the dialog.</source>
        <translation>關閉對話框。</translation>
    </message>
    <message>
        <source>Cl&amp;ose</source>
        <translation>關閉(&amp;O)</translation>
    </message>
    <message>
        <source>Elapsed: %1 s</source>
        <translation>已使用時間：%1 秒</translation>
    </message>
    <message>
        <source>Multiple lines pasted. Use Browse to select a hash file, or paste one hash.</source>
        <translation>貼上了多行內容。請使用「瀏覽」選擇雜湊檔案，或只貼上一個雜湊。</translation>
    </message>
    <message>
        <source>Input changed. Identify it again.</source>
        <translation>輸入已變更。請重新識別。</translation>
    </message>
    <message>
        <source>hashcat returned more output than expected.</source>
        <translation>hashcat 傳回的輸出超出預期。</translation>
    </message>
    <message>
        <source>&amp;Apply mode to attack</source>
        <translation>套用模式至攻擊(&amp;A)</translation>
    </message>
    <message>
        <source>&amp;Stop</source>
        <translation>停止(&amp;S)</translation>
    </message>
    <message>
        <source>Select a hash file</source>
        <translation>選擇雜湊檔案</translation>
    </message>
    <message>
        <source>Enter a hash or select a hash file first.</source>
        <translation>請先輸入雜湊或選擇雜湊檔案。</translation>
    </message>
    <message>
        <source>No hashcat executable is configured. Set one in Settings.</source>
        <translation>尚未設定 hashcat 可執行檔。請在設定中指定。</translation>
    </message>
    <message>
        <source>The configured hashcat executable is not found:
%1</source>
        <translation>找不到已設定的 hashcat 可執行檔：
%1</translation>
    </message>
    <message>
        <source>Identifying hash…</source>
        <translation>正在識別雜湊…</translation>
    </message>
    <message>
        <source>&amp;Apply mode and hash to attack</source>
        <translation>套用模式和雜湊至攻擊(&amp;A)</translation>
    </message>
    <message>
        <source>Identification canceled.</source>
        <translation>識別已取消。</translation>
    </message>
    <message>
        <source>hashcat timed out while identifying the hash.</source>
        <translation>hashcat 識別雜湊時逾時。</translation>
    </message>
    <message>
        <source>No hash modes match this structure.</source>
        <translation>沒有雜湊模式與此結構相符。</translation>
    </message>
    <message>
        <source>1 hash mode matches this structure. Select it and apply the mode and hash to the attack.</source>
        <translation>有 1 種雜湊模式與此結構相符。請選取它，並將模式和雜湊套用到攻擊。</translation>
    </message>
    <message>
        <source>1 hash mode matches this structure. Select it and apply the mode to the attack.</source>
        <translation>有 1 種雜湊模式與此結構相符。請選取它，並將模式套用到攻擊。</translation>
    </message>
    <message>
        <source>%1 hash modes match this structure. Select one and apply the mode and hash to the attack.</source>
        <translation>有 %1 種雜湊模式與此結構相符。請選取一種，並將模式和雜湊套用到攻擊。</translation>
    </message>
    <message>
        <source>%1 hash modes match this structure. Select one and apply the mode to the attack.</source>
        <translation>有 %1 種雜湊模式與此結構相符。請選取一種，並將模式套用到攻擊。</translation>
    </message>
    <message>
        <source>Canceling…</source>
        <translation>正在取消…</translation>
    </message>
    <message>
        <source>Another hashcat instance is using this session. Close it and try again.</source>
        <translation>另一個 hashcat 執行個體正在使用此工作階段。請關閉後重試。</translation>
    </message>
    <message>
        <source>hashcat could not load any hashes from the input.</source>
        <translation>hashcat 無法從輸入中載入任何雜湊。</translation>
    </message>
    <message>
        <source>The input contains characters hashcat cannot encode.</source>
        <translation>輸入包含 hashcat 無法編碼的字元。</translation>
    </message>
    <message>
        <source>hashcat reported:
%1</source>
        <translation>hashcat 回報：
%1</translation>
    </message>
    <message>
        <source>hashcat’s output could not be parsed. Check the hashcat version or report a bug.</source>
        <translation>無法解析 hashcat 的輸出。請檢查 hashcat 版本或回報錯誤。</translation>
    </message>
</context>
<context>
    <name>LaunchMessage</name>
    <message>
        <source>Windows executable names include their extension, for example hashcat.exe.</source>
        <translation>Windows 可執行檔名稱包含其副檔名，例如 hashcat.exe。</translation>
    </message>
    <message>
        <source>hash file</source>
        <translation>雜湊檔案</translation>
    </message>
    <message>
        <source>outfile</source>
        <translation>輸出檔案</translation>
    </message>
    <message>
        <source>potfile</source>
        <translation>potfile</translation>
    </message>
    <message>
        <source>wordlist</source>
        <translation>字典</translation>
    </message>
    <message>
        <source>rules file</source>
        <translation>規則檔案</translation>
    </message>
    <message>
        <source>PCFG ruleset</source>
        <translation>PCFG 規則集</translation>
    </message>
    <message>
        <source>table</source>
        <translation>表格</translation>
    </message>
    <message>
        <source>cache folder</source>
        <translation>快取資料夾</translation>
    </message>
    <message>
        <source>Please choose a hash file.</source>
        <translation>請選擇一個雜湊檔案。</translation>
    </message>
    <message>
        <source>Navigate to &lt;b&gt;%1 → %2&lt;/b&gt; to configure the path to the hashcat executable.</source>
        <translation>請前往 &lt;b&gt;%1 → %2&lt;/b&gt; 設定 hashcat 可執行檔的路徑。</translation>
    </message>
    <message>
        <source>The configured hashcat executable does not exist:
%1
Navigate to %2 → %3 to change it.</source>
        <translation>設定的 hashcat 可執行檔不存在：
%1
請前往 %2 → %3 進行修改。</translation>
    </message>
    <message>
        <source>The configured hashcat path is not an executable file:
%1
Navigate to %2 → %3 to change it.</source>
        <translation>已設定的 hashcat 路徑不是可執行檔：
%1
請前往 %2 → %3 進行修改。</translation>
    </message>
    <message>
        <source>Navigate to &lt;b&gt;%1 → %2&lt;/b&gt; to select the terminal used for launching.</source>
        <translation>請前往 &lt;b&gt;%1 → %2&lt;/b&gt; 選擇用於啟動的終端機。</translation>
    </message>
    <message>
        <source>The configured terminal “%1” is not available. Available terminals: %2
Navigate to %3 → %4 to change it.</source>
        <translation>已設定的終端機「%1」無法使用。可用的終端機：%2
請前往 %3 → %4 進行修改。</translation>
    </message>
    <message>
        <source>This mode needs at least one wordlist.</source>
        <translation>此模式需要至少一個字典。</translation>
    </message>
    <message>
        <source>The %1 does not exist:
%2</source>
        <translation>%1不存在：
%2</translation>
    </message>
    <message>
        <source>This mode needs exactly %1 wordlists (left, right).
Currently selected: %2.</source>
        <translation>此模式需要恰好 %1 個字典（左、右）。
目前已選擇：%2 個。</translation>
    </message>
    <message>
        <source>Maximum number of wordlists for this mode: %1.
Currently selected: %2.</source>
        <translation>此模式的字典數量上限為 %1。
目前已選擇：%2 個。</translation>
    </message>
    <message>
        <source>hashcat pairs the two files by line here; this GUI offers only one wordlist for that role.</source>
        <translation>在此處 hashcat 會逐行配對兩個檔案；此介面只為該角色提供一個字典。</translation>
    </message>
    <message>
        <source>This wordlist has to be a file: hashcat reads it as a single list (the ?q side, a feed’s wordlist, or the mode 7 wordlist of a run without -O or rules), and a folder cannot be used there:
%1</source>
        <translation>此字典必須是檔案：hashcat 會將其視為單一清單讀取（?q 端、feed 的字典，或未使用 -O 或規則的模式 7 執行所用的字典），且該處不能使用資料夾：
%1</translation>
    </message>
    <message>
        <source>A custom charset is used only inside a mask, and this run named no mask. Add a mask= setting that references ?1–?4, for example mask=?1?1?1?1, or a contains= setting such as contains=?1?d?d?d, or clear the custom charset.</source>
        <translation>自訂字元集只能在遮罩內使用，但這次執行未指定遮罩。請新增引用 ?1–?4 的 mask= 設定（例如 mask=?1?1?1?1），或 contains= 設定（例如 contains=?1?d?d?d），或清除自訂字元集。</translation>
    </message>
    <message>
        <source>The skip value must be a whole number from 0 to %1:
%2</source>
        <translation>跳過值必須是 0 到 %1 的整數：
%2</translation>
    </message>
    <message>
        <source>The limit value must be a whole number from 1 to %1:
%2</source>
        <translation>限制值必須是 1 到 %1 的整數：
%2</translation>
    </message>
    <message>
        <source>A rules file has to be a file; hashcat does not read a folder with -r:
%1</source>
        <translation>規則檔案必須是檔案；hashcat 不會以 -r 讀取資料夾：
%1</translation>
    </message>
    <message>
        <source>A PCFG ruleset folder needs Grammar/grammar.txt; choose a ruleset file instead:
%1</source>
        <translation>PCFG 規則集資料夾需要 Grammar/grammar.txt；請改選規則集檔案：
%1</translation>
    </message>
    <message>
        <source>This mode needs a mask.</source>
        <translation>此模式需要一個遮罩。</translation>
    </message>
    <message>
        <source>This mode needs at least one table.</source>
        <translation>此模式需要至少一個表格。</translation>
    </message>
    <message>
        <source>This mode needs a feed: a bundled name (wordlist, stdin, random, …) or the path of a feed file.</source>
        <translation>此模式需要一個 feed：內建名稱（wordlist、stdin、random、…）或 feed 檔案的路徑。</translation>
    </message>
    <message>
        <source>This mode pairs the wordlists with the mask; the mask needs a ?w for the word.</source>
        <translation>此模式將字典與遮罩配對；遮罩需要一個 ?w 來代表單字。</translation>
    </message>
    <message>
        <source>The mask contains more than one ?w.</source>
        <translation>遮罩包含多個 ?w。</translation>
    </message>
    <message>
        <source>The mask contains a ?q before the first ?w.</source>
        <translation>遮罩在第一個 ?w 之前包含 ?q。</translation>
    </message>
    <message>
        <source>The mask contains more than one ?q.</source>
        <translation>遮罩包含多個 ?q。</translation>
    </message>
    <message>
        <source>The mask names a second word with ?q, but only one wordlist is selected.</source>
        <translation>遮罩用 ?q 指定了第二個單字，但只選擇了一個字典。</translation>
    </message>
    <message>
        <source>Two wordlists are selected, but the mask has no ?q for the second one.</source>
        <translation>已選擇兩個字典，但遮罩中沒有用於第二個字典的 ?q。</translation>
    </message>
    <message>
        <source>The increment is not offered in this hybrid mode.</source>
        <translation>此混合模式不提供遞增功能。</translation>
    </message>
    <message>
        <source>The ?w and ?q markers are only offered in the hybrid mode (mask + wordlists).</source>
        <translation>?w 和 ?q 標記僅在混合模式（遮罩 + 字典）中提供。</translation>
    </message>
    <message>
        <source>The PCFG feed reads at most %1 rulesets.
Currently selected: %2.</source>
        <translation>PCFG feed 最多讀取 %1 個規則集。
目前已選擇：%2 個。</translation>
    </message>
    <message>
        <source>The setting “%1” is not valid for this mode.</source>
        <translation>設定「%1」對此模式無效。</translation>
    </message>
    <message>
        <source>The token “%1” is not a setting; settings are written as key=value.</source>
        <translation>token「%1」不是設定；設定應寫成 key=value 的形式。</translation>
    </message>
    <message>
        <source>The settings line applies only while the words come from the hash file. Clear either the settings line or the wordlist list.</source>
        <translation>設定列僅在單字來自雜湊檔案時才適用。請清除設定列或字典清單之一。</translation>
    </message>
    <message>
        <source>The hash type 4000 describes its hashes as a recipe, for example
md5(md5(salt) . pass). Enter it in the hash recipe field.</source>
        <translation>雜湊類型 4000 以配方的形式描述其雜湊，例如
md5(md5(salt) . pass)。請在雜湊配方欄位中輸入。</translation>
    </message>
    <message>
        <source>The minimum increment length is larger than the maximum.</source>
        <translation>遞增的最小長度大於最大長度。</translation>
    </message>
    <message>
        <source>Enter an outfile format: one or more comma-separated numbers from 1 to 6.</source>
        <translation>請輸入輸出檔案格式：一個或多個 1 到 6 的數字，以逗號分隔。</translation>
    </message>
    <message>
        <source>The outfile format must be one or more comma-separated numbers from 1 to 6:
%1</source>
        <translation>輸出檔案格式必須是一個或多個 1 到 6 的數字，以逗號分隔：
%1</translation>
    </message>
    <message>
        <source>The outfile must be a writable file, or a new file in an existing writable folder:
%1</source>
        <translation>輸出檔案必須是可寫入的檔案，或現有可寫入資料夾中的新檔案：
%1</translation>
    </message>
    <message>
        <source>The cache path must be an existing directory:
%1</source>
        <translation>快取路徑必須是已存在的目錄：
%1</translation>
    </message>
    <message>
        <source>The potfile path must be a writable file, or a new file in an existing writable folder:
%1</source>
        <translation>potfile 路徑必須是可寫入的檔案，或已存在可寫入資料夾中的新檔案：
%1</translation>
    </message>
    <message>
        <source>The device types must be 1 (CPU) or 2 (GPU), separated by commas:
%1</source>
        <translation>裝置類型必須是 1（CPU）或 2（GPU），以逗號分隔：
%1</translation>
    </message>
    <message>
        <source>The CPU affinity must be a comma-separated list of CPU numbers:
%1</source>
        <translation>CPU 親和性必須是以逗號分隔的 CPU 編號清單：
%1</translation>
    </message>
    <message>
        <source>The backend devices must be a comma-separated list of device numbers starting at 1:
%1</source>
        <translation>後端裝置必須是以逗號分隔、從 1 開始的裝置編號清單：
%1</translation>
    </message>
    <message>
        <source>The session name must not contain a path separator:
%1</source>
        <translation>工作階段名稱不能包含路徑分隔符號：
%1</translation>
    </message>
    <message>
        <source>A table has to be a file; hashcat does not read a folder:
%1</source>
        <translation>表格必須是檔案；hashcat 不讀取資料夾：
%1</translation>
    </message>
    <message>
        <source>The %1 and the %2 use the same path:
%3
hashcat writes one or both of them, so a run could change the file. Choose different paths.</source>
        <translation>%1 和 %2 使用相同的路徑：
%3
hashcat 會寫入其中之一或兩者，因此執行可能會變更檔案。請選擇不同的路徑。</translation>
    </message>
    <message>
        <source>The increment cannot be combined with the speed-only option.</source>
        <translation>遞增不能與僅測速選項同時使用。</translation>
    </message>
    <message>
        <source>Removing cracked hashes is not possible in the association attack mode.</source>
        <translation>在「關聯」攻擊模式下無法移除已破解的雜湊。</translation>
    </message>
    <message>
        <source>Keep guessing cannot be combined with removing cracked hashes from the hash file. Clear either option.</source>
        <translation>持續猜測不能與從雜湊檔案中移除已破解的雜湊同時使用。請清除其中一個選項。</translation>
    </message>
    <message>
        <source>This value contains a control character that cannot be passed to hashcat:
%1
Remove the character and try again.</source>
        <translation>此值包含無法傳遞給 hashcat 的控制字元：
%1
請移除該字元後重試。</translation>
    </message>
    <message>
        <source>The configured terminal “%1” is not available.</source>
        <translation>已設定的終端機「%1」無法使用。</translation>
    </message>
    <message>
        <source>The command line is too long for a PowerShell terminal. The encoded script must fit into 32,767 characters, which leaves room for about 12,000 ASCII characters of hashcat arguments. Shorten the argument lists or their values and try again.</source>
        <translation>命令列對於 PowerShell 終端機來說過長。編碼後的指令碼必須能放入 32,767 個字元，這為 hashcat 參數留出約 12,000 個 ASCII 字元的空間。請縮短參數清單或其值後重試。</translation>
    </message>
</context>
<context>
    <name>MainWindow</name>
    <message>
        <source>Attack</source>
        <translation>攻擊</translation>
    </message>
    <message>
        <source>Salt is hex</source>
        <translation>鹽值為十六進位</translation>
    </message>
    <message>
        <source>Attack mode. Each choice reveals its own options below.</source>
        <translation>攻擊模式。每個選項會在下方顯示各自的選項。</translation>
    </message>
    <message>
        <source>Hash recipe for mode 4000, e.g. md5(md5(salt) . pass). The GUI quotes it for the shell automatically.</source>
        <translation>模式 4000 的雜湊配方，例如 md5(md5(salt) . pass)。圖形介面會自動為 shell 加上引號。</translation>
    </message>
    <message>
        <source>Wordlists</source>
        <translation>字典</translation>
    </message>
    <message>
        <source>Move the current wordlist up.</source>
        <translation>將目前的字典上移。</translation>
    </message>
    <message>
        <source>Move current wordlist up</source>
        <translation>上移目前的字典</translation>
    </message>
    <message>
        <source>Move the current wordlist down.</source>
        <translation>將目前的字典下移。</translation>
    </message>
    <message>
        <source>Move current wordlist down</source>
        <translation>下移目前的字典</translation>
    </message>
    <message>
        <source>Add folder…</source>
        <translation>新增資料夾…</translation>
    </message>
    <message>
        <source>Remove</source>
        <translation>移除</translation>
    </message>
    <message>
        <source>Only checked rows are used. A folder is one wordlist: hashcat reads the files directly inside it.</source>
        <translation>僅使用已勾選的列。一個資料夾視為一個字典：hashcat 會讀取其中直接包含的檔案。</translation>
    </message>
    <message>
        <source>Wordlist is hex</source>
        <translation>字典為十六進位</translation>
    </message>
    <message>
        <source>Settings (no wordlist):</source>
        <translation>設定（無字典）：</translation>
    </message>
    <message>
        <source>Space-separated key=value settings for attack mode 9, e.g. phases=words,rules or rules.rulefile=…. Only used without a wordlist. The default phases=words,rules,pcfg never ends (the pcfg phase is unbounded); set phases=words,rules for a bounded run.</source>
        <translation>攻擊模式 9 的以空格分隔的 key=value 設定，例如 phases=words,rules 或 rules.rulefile=…。僅在沒有字典時使用。預設值 phases=words,rules,pcfg 永遠不會結束（pcfg 階段沒有上限）；請設定 phases=words,rules 以取得有限的執行。</translation>
    </message>
    <message>
        <source>PCFG</source>
        <translation>PCFG</translation>
    </message>
    <message>
        <source>Name:</source>
        <translation>名稱：</translation>
    </message>
    <message>
        <source>A bundled or installed ruleset name, such as default-passwords or hints. A slash means a path; hashcat searches its profile and shared pcfg folders first.</source>
        <translation>內建或已安裝的規則集名稱，例如 default-passwords 或 hints。包含斜線表示路徑；hashcat 會先在其設定檔資料夾和共用的 pcfg 資料夾中搜尋。</translation>
    </message>
    <message>
        <source>default-passwords, hints, or a ruleset path</source>
        <translation>default-passwords、hints，或規則集路徑</translation>
    </message>
    <message>
        <source>Add a bundled or installed ruleset by name.</source>
        <translation>依名稱新增內建或已安裝的規則集。</translation>
    </message>
    <message>
        <source>Add ruleset name</source>
        <translation>新增規則集名稱</translation>
    </message>
    <message>
        <source>A ruleset file, a folder with Grammar/grammar.txt, or a bundled name. Unchecked rows are skipped; leaving the list empty runs default-passwords. At most 16 rulesets.</source>
        <translation>規則集檔案、包含 Grammar/grammar.txt 的資料夾，或內建名稱。未勾選的列會略過；清單留空時會執行 default-passwords。最多 16 個規則集。</translation>
    </message>
    <message>
        <source>A ruleset folder needs a Grammar/grammar.txt.</source>
        <translation>規則集資料夾需要包含 Grammar/grammar.txt。</translation>
    </message>
    <message>
        <source>Move the current ruleset up.</source>
        <translation>將目前的規則集上移。</translation>
    </message>
    <message>
        <source>Move current ruleset up</source>
        <translation>上移目前的規則集</translation>
    </message>
    <message>
        <source>Move the current ruleset down.</source>
        <translation>將目前的規則集下移。</translation>
    </message>
    <message>
        <source>Move current ruleset down</source>
        <translation>下移目前的規則集</translation>
    </message>
    <message>
        <source>One positive number per ruleset, colon-separated, e.g. 2:1; the count must match the number of rulesets.</source>
        <translation>每個規則集一個正數，以冒號分隔，例如 2:1；數量必須與規則集的數量一致。</translation>
    </message>
    <message>
        <source>Threads:</source>
        <translation>執行緒：</translation>
    </message>
    <message>
        <source>Cores that generate base words (0–16); 0 runs on the calling thread.</source>
        <translation>產生基礎單字的 CPU 核心數（0–16）；0 表示在呼叫端執行緒中執行。</translation>
    </message>
    <message>
        <source>auto</source>
        <translation>自動</translation>
    </message>
    <message>
        <source>1.0–64.0; decimal point is a dot, not the locale separator.</source>
        <translation>1.0–64.0；小數點為英文句點，而非地區設定中的分隔符號。</translation>
    </message>
    <message>
        <source>Walk:</source>
        <translation>Walk:</translation>
    </message>
    <message>
        <source>1 (default) steps to the next base word where the ordering allows (the fast path); 0 unranks every base word. The candidates are identical either way.</source>
        <translation>設為 1（預設）時，在順序允許的情況下直接步進到下一個基礎單字（快速路徑）；設為 0 時對每個基礎單字重新進行反排名（unranking）。兩種方式產生的候選完全相同。</translation>
    </message>
    <message>
        <source>Mask:</source>
        <translation>遮罩：</translation>
    </message>
    <message>
        <source>A mask selects the candidates the grammar may spell. ?1–?4 insert a custom charset. Cannot combine with omen=1, or hintaccount without hintwords/hintfile.</source>
        <translation>遮罩用於選擇語法可以產生的候選。?1–?4 插入自訂字元集。不能與 omen=1 組合使用，也不能在沒有 hintwords/hintfile 的情況下與 hintaccount 組合使用。</translation>
    </message>
    <message>
        <source>Contains:</source>
        <translation>包含：</translation>
    </message>
    <message>
        <source>Fragments every candidate must hold, in mask syntax, comma-separated, e.g. 19?d?d,tom. At most 8, non-empty and distinct; placements may not overlap. Cannot combine with mask, omen=1, or hintaccount without hintwords/hintfile.</source>
        <translation>每個候選都必須包含的片段，使用遮罩語法並以逗號分隔，例如 19?d?d,tom。最多 8 個，不得為空且須互不相同；位置不得重疊。不能與 mask 或 omen=1 組合，也不能在沒有 hintwords/hintfile 的情況下與 hintaccount 組合。</translation>
    </message>
    <message>
        <source>Extra settings (key=value):</source>
        <translation>額外設定（key=value）：</translation>
    </message>
    <message>
        <source>Table</source>
        <translation>表格</translation>
    </message>
    <message>
        <source>Every checked row after the wordlist is a table.</source>
        <translation>字典之後每個已勾選的列都是一個表格。</translation>
    </message>
    <message>
        <source>Add tables…</source>
        <translation>新增表格…</translation>
    </message>
    <message>
        <source>Identity:</source>
        <translation>Identity:</translation>
    </message>
    <message>
        <source>Template:</source>
        <translation>Template:</translation>
    </message>
    <message>
        <source>Single:</source>
        <translation>Single:</translation>
    </message>
    <message>
        <source>Cap:</source>
        <translation>Cap:</translation>
    </message>
    <message>
        <source>Maxperm:</source>
        <translation>Maxperm:</translation>
    </message>
    <message>
        <source>Generic feed</source>
        <translation>通用 feed</translation>
    </message>
    <message>
        <source>Feed:</source>
        <translation>feed：</translation>
    </message>
    <message>
        <source>Browse…</source>
        <translation>瀏覽…</translation>
    </message>
    <message>
        <source>Argument:</source>
        <translation>參數：</translation>
    </message>
    <message>
        <source>&amp;Session name:</source>
        <translation>工作階段名稱(&amp;S)：</translation>
    </message>
    <message>
        <source>R&amp;untime limit:</source>
        <translation>執行時限(&amp;U)：</translation>
    </message>
    <message>
        <source>&amp;Device types:</source>
        <translation>裝置類型(&amp;D)：</translation>
    </message>
    <message>
        <source>Potfile:</source>
        <translation>potfile：</translation>
    </message>
    <message>
        <source>Read and write recovered hashes in this potfile instead of the default one.</source>
        <translation>在此 potfile（而非預設 potfile）中讀寫已復原的雜湊。</translation>
    </message>
    <message>
        <source>Choose the potfile path.</source>
        <translation>選擇 potfile 路徑。</translation>
    </message>
    <message>
        <source>Choose potfile</source>
        <translation>選擇 potfile</translation>
    </message>
    <message>
        <source>Copy as PowerShell script</source>
        <translation>複製為 PowerShell 指令碼</translation>
    </message>
    <message>
        <source>Add</source>
        <translation>新增</translation>
    </message>
    <message>
        <source>Move the current table up.</source>
        <translation>將目前的表格上移。</translation>
    </message>
    <message>
        <source>Move current table up</source>
        <translation>上移目前的表格</translation>
    </message>
    <message>
        <source>Move the current table down.</source>
        <translation>將目前的表格下移。</translation>
    </message>
    <message>
        <source>Move current table down</source>
        <translation>下移目前的表格</translation>
    </message>
    <message>
        <source>Keep only the first N replacements of each source token in the table; 0 means no limit (max 4294967295). Applies to single=1 too.</source>
        <translation>在表格中，每個來源 token 只保留前 N 個替代；0 表示不限制（上限 4294967295）。也適用於 single=1。</translation>
    </message>
    <message>
        <source>wordlist, stdin, random, association, pcfg, table, hybrid, mask, prince, tokenmask, or a feed path</source>
        <translation>wordlist、stdin、random、association、pcfg、table、hybrid、mask、prince、tokenmask，或 feed 路徑</translation>
    </message>
    <message>
        <source>Arguments the feed reads, in order; only checked rows are used.</source>
        <translation>feed 依序讀取的參數；僅使用已勾選的列。</translation>
    </message>
    <message>
        <source>Move the current feed argument up.</source>
        <translation>將目前的 feed 參數上移。</translation>
    </message>
    <message>
        <source>Move current feed argument up</source>
        <translation>上移目前的 feed 參數</translation>
    </message>
    <message>
        <source>Move the current feed argument down.</source>
        <translation>將目前的 feed 參數下移。</translation>
    </message>
    <message>
        <source>Move current feed argument down</source>
        <translation>下移目前的 feed 參數</translation>
    </message>
    <message>
        <source>PRINCE</source>
        <translation>PRINCE</translation>
    </message>
    <message>
        <source>&amp;Shortest candidate:</source>
        <translation>最短候選(&amp;S)：</translation>
    </message>
    <message>
        <source>Shortest candidate in bytes (1–32). Empty uses hashcat’s default of 1.</source>
        <translation>最短候選長度（位元組，1–32）。留空則使用 hashcat 的預設值 1。</translation>
    </message>
    <message>
        <source>Longest &amp;password:</source>
        <translation>最長密碼(&amp;P)：</translation>
    </message>
    <message>
        <source>Longest candidate in bytes (1–32). Empty uses hashcat’s default of 16.</source>
        <translation>最長候選長度（位元組，1–32）。留空則使用 hashcat 的預設值 16。</translation>
    </message>
    <message>
        <source>Fewest e&amp;lements:</source>
        <translation>最少元素(&amp;L)：</translation>
    </message>
    <message>
        <source>Fewest words per chain (1–32). Empty uses 1.</source>
        <translation>每條鏈的最少單字數（1–32）。留空則使用 1。</translation>
    </message>
    <message>
        <source>Most eleme&amp;nts:</source>
        <translation>最多元素(&amp;N)：</translation>
    </message>
    <message>
        <source>Most words per chain (0–32). 0 or empty uses min(pw-max, 8); chains beyond 8 elements are skipped.</source>
        <translation>每條鏈的最多單字數（0–32）。0 或留空則使用 min(pw-max, 8)；超過 8 個元素的鏈會略過。</translation>
    </message>
    <message>
        <source>Wordlist &amp;quota:</source>
        <translation>字典配額(&amp;Q)：</translation>
    </message>
    <message>
        <source>Most words to read from the wordlist (0–18446744073709551615). Empty uses hashcat’s default of 10000000; 0 reads all.</source>
        <translation>從字典讀取的最多單字數（0–18446744073709551615）。留空則使用 hashcat 的預設值 10000000；0 表示全部讀取。</translation>
    </message>
    <message>
        <source>&amp;Inner loop:</source>
        <translation>內層迴圈(&amp;I)：</translation>
    </message>
    <message>
        <source>Inner loop width as a power of two (4–31). Empty uses 20.</source>
        <translation>內層迴圈寬度（以 2 的次方表示，4–31）。留空則使用 20。</translation>
    </message>
    <message>
        <source>Take the per-length round quotas from the wordlist (wl-dist-len=1), as princeprocessor’s --wl-dist-len does.</source>
        <translation>從字典取得各長度的回合配額（wl-dist-len=1），如同 princeprocessor 的 --wl-dist-len。</translation>
    </message>
    <message>
        <source>Per-length quotas from the wordlist</source>
        <translation>從字典取得各長度配額</translation>
    </message>
    <message>
        <source>Space-separated key=value settings. The fields above cover the documented keys.</source>
        <translation>以空格分隔的 key=value 設定。上方欄位涵蓋了文件記載的鍵。</translation>
    </message>
    <message>
        <source>Space-separated key=value settings, passed through as typed. A key already set above must not appear again.</source>
        <translation>以空格分隔的 key=value 設定，會依輸入原樣傳遞。上方已設定的鍵不得重複出現。</translation>
    </message>
    <message>
        <source>Token mask</source>
        <translation>Token 遮罩</translation>
    </message>
    <message>
        <source>Shortest candidate in bytes (0–256). 0 or empty uses the hash mode’s own minimum.</source>
        <translation>最短候選長度（位元組，0–256）。0 或留空則使用雜湊模式本身的最小值。</translation>
    </message>
    <message>
        <source>Upper &amp;bound:</source>
        <translation>上限(&amp;B)：</translation>
    </message>
    <message>
        <source>Longest candidate in bytes (0–256). 0 or empty uses the hash mode’s own maximum.</source>
        <translation>最長候選長度（位元組，0–256）。0 或留空則使用雜湊模式本身的最大值。</translation>
    </message>
    <message>
        <source>Space-separated key=value settings. Use c5=…c8= to define ?5–?8 when the four charset rows are not enough.</source>
        <translation>以空格分隔的 key=value 設定。當四個字元集列不夠時，可使用 c5=…c8= 定義 ?5–?8。</translation>
    </message>
    <message>
        <source>Space-separated key=value settings, passed through as typed, e.g. c5=tokens.txt to define ?5.</source>
        <translation>以空格分隔的 key=value 設定，會依輸入原樣傳遞，例如 c5=tokens.txt 可定義 ?5。</translation>
    </message>
    <message>
        <source>Rules</source>
        <translation>規則</translation>
    </message>
    <message>
        <source>Use rules files:</source>
        <translation>使用規則檔案：</translation>
    </message>
    <message>
        <source>Treat every rules file as one list: rule counts add instead of multiplying.</source>
        <translation>將所有規則檔案視為單一清單：規則數量相加而非相乘。</translation>
    </message>
    <message>
        <source>Join rules files into one list</source>
        <translation>合併規則檔案為單一清單</translation>
    </message>
    <message>
        <source>Enable rules file slot 1 for this run.</source>
        <translation>為本次執行啟用規則檔案插槽 1。</translation>
    </message>
    <message>
        <source>Rules file for slot 1; applied to each word. Leave empty to leave the slot unused.</source>
        <translation>插槽 1 的規則檔案；套用於每個單字。留空則不使用該插槽。</translation>
    </message>
    <message>
        <source>Enable rules file slot 2 for this run.</source>
        <translation>為本次執行啟用規則檔案插槽 2。</translation>
    </message>
    <message>
        <source>Rules file for slot 2; applied to each word. Leave empty to leave the slot unused.</source>
        <translation>插槽 2 的規則檔案；套用於每個單字。留空則不使用該插槽。</translation>
    </message>
    <message>
        <source>Enable rules file slot 3 for this run.</source>
        <translation>為本次執行啟用規則檔案插槽 3。</translation>
    </message>
    <message>
        <source>Rules file for slot 3; applied to each word. Leave empty to leave the slot unused.</source>
        <translation>插槽 3 的規則檔案；套用於每個單字。留空則不使用該插槽。</translation>
    </message>
    <message>
        <source>Generate the rules automatically instead of reading them from a file.</source>
        <translation>自動產生規則，而不是從檔案中讀取。</translation>
    </message>
    <message>
        <source>Generate rules:</source>
        <translation>產生規則：</translation>
    </message>
    <message>
        <source>Wordlist rules</source>
        <translation>字典規則</translation>
    </message>
    <message>
        <source>Left rule:</source>
        <translation>左側規則：</translation>
    </message>
    <message>
        <source>Right rule:</source>
        <translation>右側規則：</translation>
    </message>
    <message>
        <source>Charset is hex</source>
        <translation>字元集為十六進位</translation>
    </message>
    <message>
        <source>Mask</source>
        <translation>遮罩</translation>
    </message>
    <message>
        <source>H&amp;ash file or hash:</source>
        <translation>雜湊檔案或雜湊(&amp;A)：</translation>
    </message>
    <message>
        <source>The hash, a file of hashes, or a .hc22000/.hccapx WPA capture.</source>
        <translation>雜湊、雜湊檔案，或 .hc22000/.hccapx 格式的 WPA 擷取檔。</translation>
    </message>
    <message>
        <source>Choose a file of hashes.</source>
        <translation>選擇一個雜湊檔案。</translation>
    </message>
    <message>
        <source>Rewrite the hash file without cracked hashes, including potfile-known ones; the potfile is untouched. Refused in attack mode 9.</source>
        <translation>重寫雜湊檔案，移除已破解的雜湊（包括 potfile 中已有的）；potfile 不會被修改。在攻擊模式 9 下會被拒絕。</translation>
    </message>
    <message>
        <source>Remove cracked hashes</source>
        <translation>移除已破解的雜湊</translation>
    </message>
    <message>
        <source>Ignore the username before the mode’s separator (usually “:”), so accounts sharing a hash are cracked once.</source>
        <translation>忽略模式分隔符號（通常為「:」）之前的使用者名稱，使共用同一雜湊的帳號只被破解一次。</translation>
    </message>
    <message>
        <source>Ignore username</source>
        <translation>忽略使用者名稱</translation>
    </message>
    <message>
        <source>Keep attacking a hash after it is cracked, to find further plaintexts such as collisions. Cannot be combined with removing cracked hashes.</source>
        <translation>雜湊被破解後仍繼續攻擊，以找到更多明文（如碰撞）。不能與移除已破解的雜湊同時使用。</translation>
    </message>
    <message>
        <source>Keep guessing</source>
        <translation>持續猜測</translation>
    </message>
    <message>
        <source>&amp;Mode:</source>
        <translation>模式(&amp;M)：</translation>
    </message>
    <message>
        <source>Hash t&amp;ype:</source>
        <translation>雜湊類型(&amp;Y)：</translation>
    </message>
    <message>
        <source>Hash &amp;recipe:</source>
        <translation>雜湊配方(&amp;R)：</translation>
    </message>
    <message>
        <source>Add one or more wordlist files. Each checked row is passed to hashcat.</source>
        <translation>新增一個或多個字典檔案。每個已勾選的列都會傳遞給 hashcat。</translation>
    </message>
    <message>
        <source>Add a folder; hashcat reads every file directly inside it as one wordlist.</source>
        <translation>新增資料夾；hashcat 會將其中直接包含的每個檔案視為一個字典。</translation>
    </message>
    <message>
        <source>Remove the selected wordlists.</source>
        <translation>移除所選字典。</translation>
    </message>
    <message>
        <source>Remove wordlists</source>
        <translation>移除字典</translation>
    </message>
    <message>
        <source>&amp;Encoding from:</source>
        <translation>編碼來源(&amp;E)：</translation>
    </message>
    <message>
        <source>Enc&amp;oding to:</source>
        <translation>編碼目標(&amp;O)：</translation>
    </message>
    <message>
        <source>PCFG rulesets</source>
        <translation>PCFG 規則集</translation>
    </message>
    <message>
        <source>Add one or more PCFG ruleset files.</source>
        <translation>新增一個或多個 PCFG 規則集檔案。</translation>
    </message>
    <message>
        <source>Add PCFG rulesets</source>
        <translation>新增 PCFG 規則集</translation>
    </message>
    <message>
        <source>Remove the selected rulesets.</source>
        <translation>移除所選規則集。</translation>
    </message>
    <message>
        <source>Remove rulesets</source>
        <translation>移除規則集</translation>
    </message>
    <message>
        <source>Sca&amp;le:</source>
        <translation>縮放(&amp;L)：</translation>
    </message>
    <message>
        <source>Quantization steps per bit (1–64).</source>
        <translation>每位元的量化步數（1–64）。</translation>
    </message>
    <message>
        <source>&amp;Costmax:</source>
        <translation>成本上限(&amp;C)：</translation>
    </message>
    <message>
        <source>Highest cost level to enumerate (1–64).</source>
        <translation>要列舉的最高成本層級（1–64）。</translation>
    </message>
    <message>
        <source>&amp;Weights:</source>
        <translation>權重(&amp;W)：</translation>
    </message>
    <message>
        <source>&amp;Kbits:</source>
        <translation>Kbits(&amp;K)：</translation>
    </message>
    <message>
        <source>Bits one inner loop may span (0–27).</source>
        <translation>一次內層迴圈可能跨越的位元數（0–27）。</translation>
    </message>
    <message>
        <source>Ma&amp;xword:</source>
        <translation>Maxword(&amp;X)：</translation>
    </message>
    <message>
        <source>Maximum candidate length the kernel builds, in 4-byte words: 0 (auto), 16 or 32.</source>
        <translation>核心建構的候選最大長度，以 4 位元組字為單位：0（自動）、16 或 32。</translation>
    </message>
    <message>
        <source>Max&amp;gain:</source>
        <translation>Maxgain(&amp;G)：</translation>
    </message>
    <message>
        <source>Space-separated key=value settings: omen, cache, lookup, pwmin, pwmax, hintaccount, hintwords, hintfile, hintrank, hintrepeat. Rulesets go first.</source>
        <translation>以空格分隔的 key=value 設定：omen、cache、lookup、pwmin、pwmax、hintaccount、hintwords、hintfile、hintrank、hintrepeat。規則集放在最前面。</translation>
    </message>
    <message>
        <source>Tables</source>
        <translation>表格</translation>
    </message>
    <message>
        <source>Add one or more table files.</source>
        <translation>新增一個或多個表格檔案。</translation>
    </message>
    <message>
        <source>Remove the selected tables.</source>
        <translation>移除所選表格。</translation>
    </message>
    <message>
        <source>Remove tables</source>
        <translation>移除表格</translation>
    </message>
    <message>
        <source>1 (default) keeps a token unchanged as a choice, 0 drops it so the table only yields variations. identity=0 excludes single=1.</source>
        <translation>設為 1（預設）時，token 會作為一個選項原樣保留；設為 0 時捨棄它，表格只產生變體。identity=0 會排除 single=1。</translation>
    </message>
    <message>
        <source>1 reads the wordlist as patterns: no word is returned unchanged and unmatched words are dropped. 0 (default) keeps them.</source>
        <translation>設為 1 時，將字典作為模式讀取：不會原樣傳回任何單字，未符合的單字會被捨棄。設為 0（預設）時則保留它們。</translation>
    </message>
    <message>
        <source>single=1: one substitution per candidate instead of the cross product; fewer candidates, more host work on fast hashes.</source>
        <translation>single=1：每個候選只做一次替換，而不是取笛卡兒積；候選較少，但在快速雜湊上主機的工作量較大。</translation>
    </message>
    <message>
        <source>How much of a word’s cross product the host enumerates before giving up; 0 means no limit.</source>
        <translation>主機在放棄前會列舉一個單字笛卡兒積中的多少組合；0 表示不限制。</translation>
    </message>
    <message>
        <source>Key=value settings separated by spaces; everything after the first one is a setting, so tables come first.</source>
        <translation>以空格分隔的 key=value 設定；第一個之後的所有內容都是設定，因此表格要放在最前面。</translation>
    </message>
    <message>
        <source>Feed name or path. A slash means a path; otherwise hashcat tries feed_&lt;name&gt;, rust_&lt;name&gt;, then &lt;name&gt; in its feeds directory.</source>
        <translation>feed 名稱或路徑。包含斜線表示路徑；否則 hashcat 會在其 feed 目錄中依序嘗試 feed_&lt;name&gt;、rust_&lt;name&gt; 和 &lt;name&gt;。</translation>
    </message>
    <message>
        <source>Browse for a feed plugin instead of naming it.</source>
        <translation>瀏覽選取 feed 外掛程式，而不是輸入其名稱。</translation>
    </message>
    <message>
        <source>Browse for a feed plugin</source>
        <translation>瀏覽 feed 外掛程式</translation>
    </message>
    <message>
        <source>Argument passed to the feed; meaning and count depend on the feed (the wordlist feed takes wordlist paths).</source>
        <translation>傳遞給 feed 的參數；意義和數量取決於 feed（wordlist feed 接受字典路徑）。</translation>
    </message>
    <message>
        <source>Add an argument for the feed, in order.</source>
        <translation>為 feed 依序新增一個參數。</translation>
    </message>
    <message>
        <source>Add feed argument</source>
        <translation>新增 feed 參數</translation>
    </message>
    <message>
        <source>Feed arguments</source>
        <translation>feed 參數</translation>
    </message>
    <message>
        <source>Remove the selected feed arguments.</source>
        <translation>移除所選 feed 參數。</translation>
    </message>
    <message>
        <source>Remove feed arguments</source>
        <translation>移除 feed 參數</translation>
    </message>
    <message>
        <source>Read rules from the files below instead of generating them.</source>
        <translation>從下方的檔案讀取規則，而不是產生規則。</translation>
    </message>
    <message>
        <source>Rules file 1:</source>
        <translation>規則檔案 1：</translation>
    </message>
    <message>
        <source>Choose the rules file for slot 1.</source>
        <translation>選擇插槽 1 的規則檔案。</translation>
    </message>
    <message>
        <source>Open rules file 1</source>
        <translation>開啟規則檔案 1</translation>
    </message>
    <message>
        <source>Rules file 2:</source>
        <translation>規則檔案 2：</translation>
    </message>
    <message>
        <source>Choose the rules file for slot 2.</source>
        <translation>選擇插槽 2 的規則檔案。</translation>
    </message>
    <message>
        <source>Open rules file 2</source>
        <translation>開啟規則檔案 2</translation>
    </message>
    <message>
        <source>Rules file 3:</source>
        <translation>規則檔案 3：</translation>
    </message>
    <message>
        <source>Choose the rules file for slot 3.</source>
        <translation>選擇插槽 3 的規則檔案。</translation>
    </message>
    <message>
        <source>Open rules file 3</source>
        <translation>開啟規則檔案 3</translation>
    </message>
    <message>
        <source>Number of random rules hashcat generates (-g). Only used with Generate rules; no rules file is read.</source>
        <translation>hashcat 產生的隨機規則數量（-g）。僅在使用「產生規則」時有效；不會讀取規則檔案。</translation>
    </message>
    <message>
        <source>Increment mask length</source>
        <translation>遞增遮罩長度</translation>
    </message>
    <message>
        <source>Min:</source>
        <translation>最小：</translation>
    </message>
    <message>
        <source>Minimum mask length; 0 omits the flag and uses hashcat’s default (1).</source>
        <translation>遮罩最小長度；0 表示省略該選項並使用 hashcat 的預設值（1）。</translation>
    </message>
    <message>
        <source>Max:</source>
        <translation>最大：</translation>
    </message>
    <message>
        <source>Maximum mask length; 0 omits the flag and uses hashcat’s default (the mask length).</source>
        <translation>遮罩最大長度；0 表示省略該選項並使用 hashcat 的預設值（遮罩長度）。</translation>
    </message>
    <message>
        <source>Grow the mask from the right end instead of the left (hashcat -ii).</source>
        <translation>從右端而非左端增長遮罩（hashcat -ii）。</translation>
    </message>
    <message>
        <source>Right-to-left</source>
        <translation>從右到左</translation>
    </message>
    <message>
        <source>Custom charsets</source>
        <translation>自訂字元集</translation>
    </message>
    <message>
        <source>Use ?1 in the mask to insert this charset.</source>
        <translation>在遮罩中使用 ?1 以插入此字元集。</translation>
    </message>
    <message>
        <source>Charset 1:</source>
        <translation>字元集 1：</translation>
    </message>
    <message>
        <source>Use ?2 in the mask to insert this charset.</source>
        <translation>在遮罩中使用 ?2 以插入此字元集。</translation>
    </message>
    <message>
        <source>Charset 2:</source>
        <translation>字元集 2：</translation>
    </message>
    <message>
        <source>Use ?3 in the mask to insert this charset.</source>
        <translation>在遮罩中使用 ?3 以插入此字元集。</translation>
    </message>
    <message>
        <source>Charset 3:</source>
        <translation>字元集 3：</translation>
    </message>
    <message>
        <source>Use ?4 in the mask to insert this charset.</source>
        <translation>在遮罩中使用 ?4 以插入此字元集。</translation>
    </message>
    <message>
        <source>Charset 4:</source>
        <translation>字元集 4：</translation>
    </message>
    <message>
        <source>Interpret the mask and custom charsets as hexadecimal bytes.</source>
        <translation>將遮罩和自訂字元集解譯為十六進位位元組。</translation>
    </message>
    <message>
        <source>General</source>
        <translation>一般</translation>
    </message>
    <message>
        <source>Session and limits</source>
        <translation>工作階段與限制</translation>
    </message>
    <message>
        <source>Name hashcat uses for its restore file and status output. No path separators.</source>
        <translation>hashcat 用於其還原檔和狀態輸出的名稱。不得包含路徑分隔符號。</translation>
    </message>
    <message>
        <source>Abort the session after this many seconds; 0 runs until hashcat finishes. Maximum: one year (31536000).</source>
        <translation>在此秒數後中止工作階段；0 表示執行到 hashcat 結束。上限：一年（31536000）。</translation>
    </message>
    <message>
        <source>Periodically update the run status (speed, progress, ETA).</source>
        <translation>定期更新執行狀態（速度、進度、預估剩餘時間）。</translation>
    </message>
    <message>
        <source>Seconds between status updates; only used with automatic status. Default: 10.</source>
        <translation>狀態更新間隔秒數；僅在自動更新狀態時使用。預設：10。</translation>
    </message>
    <message>
        <source>Pin hashcat to these host CPU cores (1-based), comma-separated. 0 clears the pinning; leave empty to let hashcat decide.</source>
        <translation>將 hashcat 固定於這些主機 CPU 核心（從 1 起算，以逗號分隔）。0 會清除綁定；留空則由 hashcat 決定。</translation>
    </message>
    <message>
        <source>Devices to use, separated by commas; IDs are 1–255. Leave empty for all devices.</source>
        <translation>要使用的裝置，以逗號分隔；編號為 1–255。留空表示所有裝置。</translation>
    </message>
    <message>
        <source>The file the recovered hashes are written to. Format variables:

&lt;hash&gt; = the hash file’s name, or the whole literal hash with path-unsafe characters replaced by _ (up to 100 characters)
&lt;unixtime&gt; = current Unix timestamp.</source>
        <translation>已復原的雜湊會寫入此檔案。格式變數：

&lt;hash&gt; = 雜湊檔案的名稱，或將完整雜湊常值中的路徑不安全字元替換為 _（最多 100 個字元）
&lt;unixtime&gt; = 目前的 Unix 時間戳記。</translation>
    </message>
    <message>
        <source>Write the outfile as JSON. Cannot be combined with an explicit outfile format.</source>
        <translation>以 JSON 寫入輸出檔案。不能與明確的輸出檔案格式同時使用。</translation>
    </message>
    <message>
        <source>Disable the potfile entirely: already-cracked hashes are re-cracked and new cracks are not saved.</source>
        <translation>完全停用 potfile：已破解的雜湊會重新破解，新的破解結果不會儲存。</translation>
    </message>
    <message>
        <source>Disable the potfile</source>
        <translation>停用 potfile</translation>
    </message>
    <message>
        <source>Run hashcat in a terminal with these options. (Ctrl+Return)</source>
        <translation>在終端機中以這些選項執行 hashcat。（Ctrl+Return）</translation>
    </message>
    <message>
        <source>Copy command to clipboard. (Ctrl+Shift+C)</source>
        <translation>將命令複製到剪貼簿。（Ctrl+Shift+C）</translation>
    </message>
    <message>
        <source>&amp;Load Example Session</source>
        <translation>載入範例工作階段(&amp;L)</translation>
    </message>
    <message>
        <source>&amp;Keyboard Shortcuts…</source>
        <translation>鍵盤快速鍵(&amp;K)…</translation>
    </message>
    <message>
        <source>Show the active keyboard shortcuts.</source>
        <translation>顯示作用中的鍵盤快速鍵。</translation>
    </message>
    <message>
        <source>&amp;About</source>
        <translation>關於(&amp;A)</translation>
    </message>
    <message>
        <source>&amp;Reset Session</source>
        <translation>重設工作階段(&amp;R)</translation>
    </message>
    <message>
        <source>&amp;Quit</source>
        <translation>結束(&amp;Q)</translation>
    </message>
    <message>
        <source>About &amp;Qt</source>
        <translation>關於 Qt(&amp;Q)</translation>
    </message>
    <message>
        <source>&amp;Settings…</source>
        <translation>設定(&amp;S)…</translation>
    </message>
    <message>
        <source>Import Setti&amp;ngs…</source>
        <translation>匯入設定(&amp;N)…</translation>
    </message>
    <message>
        <source>Export Settin&amp;gs…</source>
        <translation>匯出設定(&amp;G)…</translation>
    </message>
    <message>
        <source>&amp;Export Session…</source>
        <translation>匯出工作階段(&amp;E)…</translation>
    </message>
    <message>
        <source>&amp;Import Session…</source>
        <translation>匯入工作階段(&amp;I)…</translation>
    </message>
    <message>
        <source>&amp;Copy as PowerShell Script</source>
        <translation>複製為 PowerShell 指令碼(&amp;C)</translation>
    </message>
    <message>
        <source>Copy the unencoded PowerShell script that starts hashcat.</source>
        <translation>複製用於啟動 hashcat 的未編碼 PowerShell 指令碼。</translation>
    </message>
    <message>
        <source>&amp;Identify Hash…</source>
        <translation>識別雜湊(&amp;I)…</translation>
    </message>
    <message>
        <source>Ask hashcat which hash modes match a hash.</source>
        <translation>詢問 hashcat 哪些雜湊模式與雜湊相符。</translation>
    </message>
    <message>
        <source>&amp;Backend Information…</source>
        <translation>後端資訊(&amp;B)…</translation>
    </message>
    <message>
        <source>Show the devices and backends hashcat detected.</source>
        <translation>顯示 hashcat 偵測到的裝置與後端。</translation>
    </message>
    <message>
        <source>Check Against &amp;Potfile…</source>
        <translation>對照 potfile 檢查(&amp;P)…</translation>
    </message>
    <message>
        <source>Check whether the hashes in the hash field are already in the potfile.</source>
        <translation>檢查雜湊欄位中的雜湊是否已存在於 potfile 中。</translation>
    </message>
    <message>
        <source>Potfile I&amp;nspector…</source>
        <translation>potfile 檢查器(&amp;N)…</translation>
    </message>
    <message>
        <source>Browse an explicit potfile without hash-type verification.</source>
        <translation>瀏覽指定的 potfile，無須驗證雜湊類型。</translation>
    </message>
    <message>
        <source>unlimited</source>
        <translation>無限制</translation>
    </message>
    <message>
        <source>Skip:</source>
        <translation>跳過：</translation>
    </message>
    <message>
        <source>Limit:</source>
        <translation>限制：</translation>
    </message>
    <message>
        <source>Update status automatically</source>
        <translation>自動更新狀態</translation>
    </message>
    <message>
        <source>Command preview</source>
        <translation>命令預覽</translation>
    </message>
    <message>
        <source>Ctrl+Shift+I</source>
        <translation>Ctrl+Shift+I</translation>
    </message>
    <message>
        <source>Open…</source>
        <translation>開啟…</translation>
    </message>
    <message>
        <source>Assume the salt is given in hexadecimal.</source>
        <translation>假定鹽值以十六進位給定。</translation>
    </message>
    <message>
        <source>Add files…</source>
        <translation>新增檔案…</translation>
    </message>
    <message>
        <source>Assume words in the wordlist are given in hexadecimal.</source>
        <translation>假定字典中的單字以十六進位給定。</translation>
    </message>
    <message>
        <source>Single rule applied to each word from the left wordlist.</source>
        <translation>套用於左側字典中每個單字的單一規則。</translation>
    </message>
    <message>
        <source>Single rule applied to each word from the right wordlist.</source>
        <translation>套用於右側字典中每個單字的單一規則。</translation>
    </message>
    <message>
        <source>Increment the mask length from the minimum to the maximum.</source>
        <translation>將遮罩長度從最小值遞增到最大值。</translation>
    </message>
    <message>
        <source>&#xa0;s</source>
        <translation>&#xa0;秒</translation>
    </message>
    <message>
        <source>Skip this many candidates from the start.</source>
        <translation>從開頭跳過這麼多個候選。</translation>
    </message>
    <message>
        <source>Only test this many candidates after the skipped ones.</source>
        <translation>在跳過的候選之後，僅測試這麼多個候選。</translation>
    </message>
    <message>
        <source>Ignore warnings and start hashcat anyway. Use with care.</source>
        <translation>忽略警告並強制啟動 hashcat。請謹慎使用。</translation>
    </message>
    <message>
        <source>Force (ignore warnings)</source>
        <translation>強制（忽略警告）</translation>
    </message>
    <message>
        <source>Performance</source>
        <translation>效能</translation>
    </message>
    <message>
        <source>Enable optimized kernels (limits password length)</source>
        <translation>啟用最佳化核心（會限制密碼長度）</translation>
    </message>
    <message>
        <source>Return expected speed of the attack, then quit</source>
        <translation>輸出攻擊的預期速度，然後結束</translation>
    </message>
    <message>
        <source>Choose the cache directory.</source>
        <translation>選擇快取目錄。</translation>
    </message>
    <message>
        <source>Choose cache directory</source>
        <translation>選擇快取目錄</translation>
    </message>
    <message>
        <source>Resources</source>
        <translation>資源</translation>
    </message>
    <message>
        <source>CPU affinity:</source>
        <translation>CPU 親和性：</translation>
    </message>
    <message>
        <source>Backend devices:</source>
        <translation>後端裝置：</translation>
    </message>
    <message>
        <source>Abort when any backend device exceeds this temperature in °C; 0 disables it.</source>
        <translation>當任一後端裝置超過此溫度（°C）時中止；0 表示停用。</translation>
    </message>
    <message>
        <source>&#xa0;°C</source>
        <translation>&#xa0;°C</translation>
    </message>
    <message>
        <source>Save…</source>
        <translation>儲存…</translation>
    </message>
    <message>
        <source>Copy command</source>
        <translation>複製命令</translation>
    </message>
    <message>
        <source>&amp;Help</source>
        <translation>說明(&amp;H)</translation>
    </message>
    <message>
        <source>&amp;Tools</source>
        <translation>工具(&amp;T)</translation>
    </message>
    <message>
        <source>&amp;File</source>
        <translation>檔案(&amp;F)</translation>
    </message>
    <message>
        <source>Ctrl+Q</source>
        <translation>Ctrl+Q</translation>
    </message>
    <message>
        <source>Ctrl+,</source>
        <translation>Ctrl+,</translation>
    </message>
    <message>
        <source>Ctrl+Shift+O</source>
        <translation>Ctrl+Shift+O</translation>
    </message>
    <message>
        <source>Ctrl+Shift+S</source>
        <translation>Ctrl+Shift+S</translation>
    </message>
    <message>
        <source>Ctrl+Shift+E</source>
        <translation>Ctrl+Shift+E</translation>
    </message>
    <message>
        <source>Abort above</source>
        <translation>超過以下溫度中止</translation>
    </message>
    <message>
        <source>Cache path:</source>
        <translation>快取路徑：</translation>
    </message>
    <message>
        <source>Directory hashcat keeps its cache in. Must exist.</source>
        <translation>hashcat 儲存其快取的目錄。必須存在。</translation>
    </message>
    <message>
        <source>Outfile</source>
        <translation>輸出檔案</translation>
    </message>
    <message>
        <source>Write recovered hashes to the file below, in the selected formats.</source>
        <translation>將已復原的雜湊依所選格式寫入下方的檔案。</translation>
    </message>
    <message>
        <source>Write recovered hashes to file:</source>
        <translation>將已復原的雜湊寫入檔案：</translation>
    </message>
    <message>
        <source>Choose the outfile path.</source>
        <translation>選擇輸出檔案路徑。</translation>
    </message>
    <message>
        <source>Choose outfile</source>
        <translation>選擇輸出檔案</translation>
    </message>
    <message>
        <source>Format:</source>
        <translation>格式：</translation>
    </message>
    <message>
        <source>Write JSON</source>
        <translation>寫入 JSON</translation>
    </message>
    <message>
        <source>Start</source>
        <translation>開始</translation>
    </message>
    <message>
        <source>Use hashcat’s optimized kernels (-O); they cap the maximum password length.</source>
        <translation>使用 hashcat 的最佳化核心（-O）；它們會限制密碼的最大長度。</translation>
    </message>
    <message>
        <source>Print only the attack’s speed, then quit; no cracking.</source>
        <translation>僅輸出攻擊速度，然後結束；不進行破解。</translation>
    </message>
    <message>
        <source>Built-in charsets:</source>
        <translation>內建字元集：</translation>
    </message>
    <message>
        <source>Common encodings:</source>
        <translation>常用編碼：</translation>
    </message>
    <message>
        <source>Force the internal wordlist encoding from this code. Leave empty to let hashcat decide.</source>
        <translation>強制內部字典的來源編碼為此代碼。留空則由 hashcat 決定。</translation>
    </message>
    <message>
        <source>Force the internal wordlist encoding to this code. Leave empty to let hashcat decide.</source>
        <translation>強制內部字典的目標編碼為此代碼。留空則由 hashcat 決定。</translation>
    </message>
    <message>
        <source>JSON Files (*.json)</source>
        <translation>JSON 檔案 (*.json)</translation>
    </message>
    <message>
        <source>Exported</source>
        <translation>已匯出</translation>
    </message>
    <message>
        <source>Export failed</source>
        <translation>匯出失敗</translation>
    </message>
    <message>
        <source>Import failed</source>
        <translation>匯入失敗</translation>
    </message>
    <message>
        <source>Imported</source>
        <translation>已匯入</translation>
    </message>
    <message>
        <source>Settings exported to “%1”.</source>
        <translation>設定已匯出到「%1」。</translation>
    </message>
    <message>
        <source>OpenCL device types to use, separated by commas.</source>
        <translation>要使用的 OpenCL 裝置類型，以逗號分隔。</translation>
    </message>
    <message>
        <source>Export session</source>
        <translation>匯出工作階段</translation>
    </message>
    <message>
        <source>Session exported to “%1”.</source>
        <translation>工作階段已匯出到「%1」。</translation>
    </message>
    <message>
        <source>Import session</source>
        <translation>匯入工作階段</translation>
    </message>
    <message>
        <source>Session imported from “%1”.</source>
        <translation>已從「%1」匯入工作階段。</translation>
    </message>
    <message>
        <source>Session imported from “%1”.

%2</source>
        <translation>已從「%1」匯入工作階段。

%2</translation>
    </message>
    <message>
        <source>Export settings</source>
        <translation>匯出設定</translation>
    </message>
    <message>
        <source>Import settings</source>
        <translation>匯入設定</translation>
    </message>
    <message>
        <source>Settings loaded from “%1”.</source>
        <translation>已從「%1」載入設定。</translation>
    </message>
    <message>
        <source>Review them and save to apply them.</source>
        <translation>請檢查設定並儲存以套用。</translation>
    </message>
    <message>
        <source>Load example session</source>
        <translation>載入範例工作階段</translation>
    </message>
    <message>
        <source>Reset session</source>
        <translation>重設工作階段</translation>
    </message>
    <message>
        <source>Reset every field to its default? The current session is lost.</source>
        <translation>要將所有欄位重設為預設值嗎？目前的工作階段將會遺失。</translation>
    </message>
    <message>
        <source>Session warning</source>
        <translation>工作階段警告</translation>
    </message>
    <message>
        <source>Open hash file</source>
        <translation>開啟雜湊檔案</translation>
    </message>
    <message>
        <source>Save output file</source>
        <translation>儲存輸出檔案</translation>
    </message>
    <message>
        <source>Open cache directory</source>
        <translation>開啟快取目錄</translation>
    </message>
    <message>
        <source>Add wordlists</source>
        <translation>新增字典</translation>
    </message>
    <message>
        <source>Add wordlist folder</source>
        <translation>新增字典資料夾</translation>
    </message>
    <message>
        <source>Add rulesets</source>
        <translation>新增規則集</translation>
    </message>
    <message>
        <source>Add ruleset folder</source>
        <translation>新增規則集資料夾</translation>
    </message>
    <message>
        <source>Add tables</source>
        <translation>新增表格</translation>
    </message>
    <message>
        <source>Open feed file</source>
        <translation>開啟 feed 檔案</translation>
    </message>
    <message>
        <source>Open rules file</source>
        <translation>開啟規則檔案</translation>
    </message>
    <message>
        <source>Could not start “%1”: %2</source>
        <translation>無法啟動「%1」：%2</translation>
    </message>
    <message>
        <source>Load the %1 example? The current session is lost.

The example cracks a test hash; hashcat should recover the password %2.</source>
        <translation>要載入 %1 範例嗎？目前的工作階段將會遺失。

該範例會破解一個測試雜湊；hashcat 應能復原出密碼 %2。</translation>
    </message>
    <message>
        <source>Enter a hash or select a hash file first.</source>
        <translation>請先輸入雜湊或選擇雜湊檔案。</translation>
    </message>
    <message>
        <source>No hashcat executable is configured. Set one in Settings.</source>
        <translation>尚未設定 hashcat 可執行檔。請在設定中指定。</translation>
    </message>
    <message>
        <source>Check against potfile</source>
        <translation>對照 potfile 檢查</translation>
    </message>
    <message>
        <source>Checking potfile…</source>
        <translation>正在檢查 potfile…</translation>
    </message>
    <message>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <source>Check canceled.</source>
        <translation>檢查已取消。</translation>
    </message>
    <message>
        <source>hashcat could not query the potfile.</source>
        <translation>hashcat 無法查詢 potfile。</translation>
    </message>
    <message>
        <source>Identify hash</source>
        <translation>識別雜湊</translation>
    </message>
    <message>
        <source>The hash type list is unavailable or still loading. Nothing was changed. Check the hashcat path in Settings or try again once the list is available.</source>
        <translation>雜湊類型清單無法使用或仍在載入。未做任何變更。請在設定中檢查 hashcat 路徑，或等清單可用後重試。</translation>
    </message>
    <message>
        <source>Hash mode %1 is not in this hashcat’s hash-type list. Nothing was changed.</source>
        <translation>雜湊模式 %1 不在此 hashcat 的雜湊類型清單中。未做任何變更。</translation>
    </message>
    <message>
        <source>Move the file aside to start with a fresh session? It is renamed, never deleted.</source>
        <translation>要將該檔案移開以啟動全新的工作階段嗎？檔案只會被重新命名，不會被刪除。</translation>
    </message>
    <message>
        <source>Move file aside</source>
        <translation>移開檔案</translation>
    </message>
    <message>
        <source>Keep file</source>
        <translation>保留檔案</translation>
    </message>
    <message>
        <source>The session file could not be moved to:
%1</source>
        <translation>無法將工作階段檔案移動到：
%1</translation>
    </message>
    <message>
        <source>The session file was moved to:
%1</source>
        <translation>工作階段檔案已移動到：
%1</translation>
    </message>
    <message>
        <source>Session recovery</source>
        <translation>工作階段還原</translation>
    </message>
    <message>
        <source>A session from an earlier run could not be saved in the usual place:
%1</source>
        <translation>無法將上次執行中的工作階段儲存到通常位置：
%1</translation>
    </message>
    <message>
        <source>Restore it? If not, the file is kept as a backup.</source>
        <translation>要還原它嗎？若不還原，檔案會保留為備份。</translation>
    </message>
    <message>
        <source>Restore</source>
        <translation>還原</translation>
    </message>
    <message>
        <source>The recovered session could not be moved to:
%1</source>
        <translation>無法將還原的工作階段移動到：
%1</translation>
    </message>
    <message>
        <source>The recovered session was written by a newer version.</source>
        <translation>還原的工作階段是由較新版本寫入的。</translation>
    </message>
    <message>
        <source>The recovered session could not be read:
%1</source>
        <translation>無法讀取還原的工作階段：
%1</translation>
    </message>
    <message>
        <source>Copied to the clipboard</source>
        <translation>已複製到剪貼簿</translation>
    </message>
    <message>
        <source>Select the hashcat executable under %1 → %2 first.</source>
        <translation>請先在 %1 → %2 中選擇 hashcat 可執行檔。</translation>
    </message>
    <message>
        <source>Wait until the hash type list has loaded.</source>
        <translation>請等待雜湊類型清單載入完成。</translation>
    </message>
    <message>
        <source>The hash type list is still loading. Wait until it has loaded and try again.</source>
        <translation>雜湊類型清單仍在載入。請等待載入完成後重試。</translation>
    </message>
    <message>
        <source>The configured hashcat executable is not found:
%1</source>
        <translation>找不到已設定的 hashcat 可執行檔：
%1</translation>
    </message>
    <message>
        <source>The hash algorithm (-m). Auto-detect omits -m and needs exactly one matching mode. Type to search the list.</source>
        <translation>雜湊演算法（-m）。「自動偵測」會省略 -m，且需要恰好一個相符的模式。輸入以搜尋清單。</translation>
    </message>
    <message>
        <source>Remove selected wordlists</source>
        <translation>移除所選字典</translation>
    </message>
    <message>
        <source>Remove selected PCFG rulesets</source>
        <translation>移除所選 PCFG 規則集</translation>
    </message>
    <message>
        <source>Remove selected tables</source>
        <translation>移除所選表格</translation>
    </message>
    <message>
        <source>Remove selected feed arguments</source>
        <translation>移除所選 feed 參數</translation>
    </message>
    <message>
        <source>Use ?1–?4 in a mask to insert a custom charset. A mask is used by Brute-force, the hybrid modes and PCFG’s mask= setting. In PCFG a custom charset needs mask=; a charset the mask does not reference is ignored. In the Token Mask mode each custom charset holds whole tokens: a value naming a file is one token per line, anything else is an inline set.</source>
        <translation>在遮罩中使用 ?1–?4 以插入自訂字元集。暴力破解、混合模式和 PCFG 的 mask= 設定都會使用遮罩。在 PCFG 中，自訂字元集需要 mask=；遮罩未引用的字元集會被忽略。在 Token 遮罩模式中，每個自訂字元集都以完整 token 為單位：值若為檔案名稱，表示每行一個 token，其他則視為內嵌字元集。</translation>
    </message>
    <message>
        <source>Password candidate mask. ?1–?4 insert a custom charset, ?w inserts the wordlist word and ?q a second wordlist word in the Hybrid (mask + ?w/?q) mode, and ?? is a literal ?. In Token Mask a mask position holds one token from its charset instead of one byte.</source>
        <translation>密碼候選遮罩。?1–?4 會插入自訂字元集；在混合（遮罩 + ?w/?q）模式中，?w 插入字典單字，?q 插入第二個字典單字；?? 則表示字面上的 ?。在 Token 遮罩中，遮罩位置是從其字元集取出一個 token，而不是一個位元組。</translation>
    </message>
    <message>
        <source>Outfile format to use, comma-separated with no spaces.
Default: 1,2</source>
        <translation>要使用的輸出檔案格式，以逗號分隔且不含空格。
預設：1,2</translation>
    </message>
    <message>
        <source>Next tab</source>
        <translation>下一個分頁</translation>
    </message>
    <message>
        <source>Navigation</source>
        <translation>導覽</translation>
    </message>
    <message>
        <source>Previous tab</source>
        <translation>上一個分頁</translation>
    </message>
    <message>
        <source>Not available in Association mode. Uncheck to launch.</source>
        <translation>在「關聯」模式下無法使用。取消勾選即可啟動。</translation>
    </message>
    <message>
        <source>Not available in Association mode.</source>
        <translation>在「關聯」模式下無法使用。</translation>
    </message>
    <message>
        <source>PowerShell script copied to the clipboard</source>
        <translation>PowerShell 指令碼已複製到剪貼簿</translation>
    </message>
    <message>
        <source>Launch failed</source>
        <translation>啟動失敗</translation>
    </message>
</context>
<context>
    <name>PathListActions</name>
    <message>
        <source>Remove selected rows</source>
        <translation>移除所選列</translation>
    </message>
    <message>
        <source>Remove selected %1</source>
        <translation>移除所選 %1</translation>
    </message>
    <message>
        <source>Lists</source>
        <translation>清單</translation>
    </message>
</context>
<context>
    <name>PathListController</name>
    <message>
        <source>This folder has no wordlists. hashcat reads the regular files directly inside it, not subfolders.</source>
        <translation>此資料夾中沒有字典。hashcat 讀取其中直接包含的一般檔案，不讀取子資料夾。</translation>
    </message>
    <message>
        <source>This wordlist does not exist:
%1</source>
        <translation>此字典不存在：
%1</translation>
    </message>
    <message>
        <source>This ruleset folder has no Grammar/grammar.txt:
%1</source>
        <translation>此規則集資料夾中沒有 Grammar/grammar.txt：
%1</translation>
    </message>
    <message>
        <source>This ruleset does not exist:
%1</source>
        <translation>此規則集不存在：
%1</translation>
    </message>
    <message>
        <source>A table must be a file; hashcat does not read a folder:
%1</source>
        <translation>表格必須是檔案；hashcat 不讀取資料夾：
%1</translation>
    </message>
    <message>
        <source>This table does not exist:
%1</source>
        <translation>此表格不存在：
%1</translation>
    </message>
</context>
<context>
    <name>PathMonitor</name>
    <message>
        <source>Cannot watch the directory “%1”; its entries may stay stale.</source>
        <translation>無法監看目錄「%1」；其中的項目可能不會更新。</translation>
    </message>
</context>
<context>
    <name>PotfileCheck</name>
    <message>
        <source>The hashcat path is not configured.</source>
        <translation>尚未設定 hashcat 的路徑。</translation>
    </message>
    <message>
        <source>Enter a hash or select a hash file first.</source>
        <translation>請先輸入雜湊或選擇雜湊檔案。</translation>
    </message>
    <message>
        <source>Choose a hash type. Potfile checks need an explicit hash type; Auto-detect is best-effort and can miscount. Use Tools → Identify Hash if you do not know the type.</source>
        <translation>請選擇雜湊類型。potfile 檢查需要明確的雜湊類型；「自動偵測」只是盡力而為，可能計數不準。如果不知道類型，請使用「工具 → 識別雜湊」。</translation>
    </message>
    <message>
        <source>hashcat returned more output than expected.</source>
        <translation>hashcat 傳回的輸出超出預期。</translation>
    </message>
    <message>
        <source>The potfile path is not a regular file:
%1</source>
        <translation>potfile 路徑不是一般檔案：
%1</translation>
    </message>
    <message>
        <source>The remaining hashes could not be parsed.</source>
        <translation>無法解析剩餘的雜湊。</translation>
    </message>
    <message>
        <source>Choose a hash type.</source>
        <translation>請選擇雜湊類型。</translation>
    </message>
    <message>
        <source>hashcat could not load any hashes from the input.</source>
        <translation>hashcat 無法從輸入中載入任何雜湊。</translation>
    </message>
    <message>
        <source>hashcat could not parse the input for the selected hash type. Check the hash and the hash type.</source>
        <translation>hashcat 無法依所選雜湊類型解析輸入。請檢查雜湊與雜湊類型。</translation>
    </message>
    <message>
        <source>hashcat could not query the potfile.</source>
        <translation>hashcat 無法查詢 potfile。</translation>
    </message>
</context>
<context>
    <name>PotfileExportUi</name>
    <message>
        <source>CSV (*.csv)</source>
        <translation>CSV (*.csv)</translation>
    </message>
    <message>
        <source>TSV (*.tsv *.txt)</source>
        <translation>TSV (*.tsv *.txt)</translation>
    </message>
    <message>
        <source>JSON (*.json)</source>
        <translation>JSON (*.json)</translation>
    </message>
    <message>
        <source>Export potfile results</source>
        <translation>匯出 potfile 結果</translation>
    </message>
    <message>
        <source>Export failed</source>
        <translation>匯出失敗</translation>
    </message>
    <message>
        <source>Choose a path other than the potfile.</source>
        <translation>請選擇 potfile 以外的路徑。</translation>
    </message>
    <message>
        <source>The destination is named hashcat.potfile. If this is hashcat’s live potfile, exporting overwrites it.

Export anyway?</source>
        <translation>目的地檔案名稱為 hashcat.potfile。如果這是 hashcat 正在使用的 potfile，匯出會覆蓋它。

仍要匯出嗎？</translation>
    </message>
    <message>
        <source>The file already exists:
%1

Overwrite it?</source>
        <translation>檔案已存在：
%1

要覆蓋嗎？</translation>
    </message>
    <message>
        <source>1 entry</source>
        <translation>1 筆記錄</translation>
    </message>
    <message>
        <source>%1 entries</source>
        <translation>%1 筆記錄</translation>
    </message>
    <message>
        <source>Export %1 as %2 to:
%3

The file will contain plaintext passwords. Store it locally and protect it. Spreadsheet applications may evaluate cells beginning with =, +, -, or @ as formulas; open the file as text or disable formula evaluation.</source>
        <translation>將 %1 以 %2 格式匯出到：
%3

該檔案將包含明文密碼。請將其儲存在本機並加以保護。試算表程式可能會將以 =、+、- 或 @ 開頭的儲存格當作公式；請以文字形式開啟該檔案，或停用公式計算。</translation>
    </message>
    <message>
        <source>

Only %1 of %2 entries are included.</source>
        <translation>

僅包含 %1 筆（共 %2 筆）。</translation>
    </message>
    <message>
        <source>Export plaintexts</source>
        <translation>匯出明文</translation>
    </message>
    <message>
        <source>Export</source>
        <translation>匯出</translation>
    </message>
    <message>
        <source>Export complete</source>
        <translation>匯出完成</translation>
    </message>
    <message>
        <source>Exported %1 to:
%2</source>
        <translation>已將 %1 匯出到：
%2</translation>
    </message>
</context>
<context>
    <name>PotfileExporter</name>
    <message>
        <source>Could not open the export file: %1</source>
        <translation>無法開啟匯出檔案：%1</translation>
    </message>
    <message>
        <source>Could not write the export file: %1</source>
        <translation>無法寫入匯出檔案：%1</translation>
    </message>
    <message>
        <source>Could not save the export file: %1</source>
        <translation>無法儲存匯出檔案：%1</translation>
    </message>
</context>
<context>
    <name>PotfileInspectorDialog</name>
    <message>
        <source>Potfile inspector</source>
        <translation>potfile 檢查器</translation>
    </message>
    <message>
        <source>Parsed directly; duplicates are exact repeated lines. Separator: “:”.</source>
        <translation>直接解析；重複項目是完全相同的列。分隔符號：「:」。</translation>
    </message>
    <message>
        <source>&amp;Potfile:</source>
        <translation>potfile(&amp;P)：</translation>
    </message>
    <message>
        <source>Path of the potfile to read.</source>
        <translation>要讀取的 potfile 路徑。</translation>
    </message>
    <message>
        <source>&amp;Browse…</source>
        <translation>瀏覽(&amp;B)…</translation>
    </message>
    <message>
        <source>Read the selected potfile again.</source>
        <translation>再次讀取所選 potfile。</translation>
    </message>
    <message>
        <source>&amp;Reload</source>
        <translation>重新載入(&amp;R)</translation>
    </message>
    <message>
        <source>Stop reading the potfile.</source>
        <translation>停止讀取 potfile。</translation>
    </message>
    <message>
        <source>S&amp;top</source>
        <translation>停止(&amp;T)</translation>
    </message>
    <message>
        <source>The prefilled path is a heuristic; hashcat may use another path.</source>
        <translation>預填的路徑只是推測；hashcat 可能使用其他路徑。</translation>
    </message>
    <message>
        <source>Potfile reading progress</source>
        <translation>potfile 讀取進度</translation>
    </message>
    <message>
        <source>&amp;Statistics…</source>
        <translation>統計資料(&amp;S)…</translation>
    </message>
    <message>
        <source>Show aggregate password statistics for the visible entries.</source>
        <translation>顯示可見記錄的彙總密碼統計資料。</translation>
    </message>
    <message>
        <source>&amp;Export…</source>
        <translation>匯出(&amp;E)…</translation>
    </message>
    <message>
        <source>Export the visible entries as CSV, TSV or JSON.</source>
        <translation>將可見記錄匯出為 CSV、TSV 或 JSON。</translation>
    </message>
    <message>
        <source>Close the dialog.</source>
        <translation>關閉對話框。</translation>
    </message>
    <message>
        <source>Dup</source>
        <translation>重複</translation>
    </message>
    <message>
        <source>Line</source>
        <translation>列</translation>
    </message>
    <message>
        <source>This potfile has no entries.</source>
        <translation>此 potfile 沒有記錄。</translation>
    </message>
    <message>
        <source>Choose a potfile.</source>
        <translation>請選擇一個 potfile。</translation>
    </message>
    <message>
        <source>Actions</source>
        <translation>動作</translation>
    </message>
    <message>
        <source>Cl&amp;ose</source>
        <translation>關閉(&amp;O)</translation>
    </message>
    <message>
        <source>Select a potfile</source>
        <translation>選擇 potfile</translation>
    </message>
    <message>
        <source>Canceling…</source>
        <translation>正在取消…</translation>
    </message>
    <message>
        <source>Potfile: %1</source>
        <translation>potfile：%1</translation>
    </message>
    <message>
        <source>Potfile not found: %1</source>
        <translation>找不到 potfile：%1</translation>
    </message>
    <message>
        <source>Not a regular file: %1</source>
        <translation>不是一般檔案：%1</translation>
    </message>
    <message>
        <source>Reading potfile…</source>
        <translation>正在讀取 potfile…</translation>
    </message>
    <message>
        <source>Reading canceled.</source>
        <translation>讀取已取消。</translation>
    </message>
    <message>
        <source>dup</source>
        <translation>重複</translation>
    </message>
    <message>
        <source>Both default potfile locations exist. The inspector shows the first one; use Browse to choose the other.</source>
        <translation>兩個預設 potfile 位置都存在。檢查器會顯示第一個；請使用「瀏覽」選擇另一個。</translation>
    </message>
    <message>
        <source>1 entry</source>
        <translation>1 筆記錄</translation>
    </message>
    <message>
        <source>%1 entries</source>
        <translation>%1 筆記錄</translation>
    </message>
    <message>
        <source>1 duplicate line</source>
        <translation>1 列重複</translation>
    </message>
    <message>
        <source>1 duplicate line (at least)</source>
        <translation>1 列重複（至少）</translation>
    </message>
    <message>
        <source>%1 duplicate lines</source>
        <translation>%1 列重複</translation>
    </message>
    <message>
        <source>%1 duplicate lines (at least)</source>
        <translation>%1 列重複（至少）</translation>
    </message>
    <message>
        <source>duplicate count incomplete</source>
        <translation>重複計數不完整</translation>
    </message>
    <message>
        <source>1 malformed line</source>
        <translation>1 列格式錯誤</translation>
    </message>
    <message>
        <source>%1 malformed lines</source>
        <translation>%1 列格式錯誤</translation>
    </message>
    <message>
        <source>1 encrypted entry</source>
        <translation>1 筆加密記錄</translation>
    </message>
    <message>
        <source>%1 encrypted entries</source>
        <translation>%1 筆加密記錄</translation>
    </message>
    <message>
        <source>1 entry without a password</source>
        <translation>1 筆沒有密碼的記錄</translation>
    </message>
    <message>
        <source>%1 entries without a password</source>
        <translation>%1 筆沒有密碼的記錄</translation>
    </message>
    <message>
        <source>1 incomplete line skipped</source>
        <translation>已略過 1 列不完整的內容</translation>
    </message>
    <message>
        <source>%1 incomplete lines skipped</source>
        <translation>已略過 %1 列不完整的內容</translation>
    </message>
</context>
<context>
    <name>PotfileParser</name>
    <message>
        <source>Could not open the potfile: %1</source>
        <translation>無法開啟 potfile：%1</translation>
    </message>
    <message>
        <source>Could not read the potfile: %1</source>
        <translation>無法讀取 potfile：%1</translation>
    </message>
</context>
<context>
    <name>PotfileResultUi</name>
    <message>
        <source>Reveal plaintexts to export the real values.</source>
        <translation>顯示明文以匯出真實值。</translation>
    </message>
    <message>
        <source> · showing first %1 of %2</source>
        <translation> · 僅顯示前 %1 筆（共 %2 筆）</translation>
    </message>
    <message>
        <source> · %1 hidden by filter</source>
        <translation> · %1 筆被篩選隱藏</translation>
    </message>
</context>
<context>
    <name>PotfileResultsDialog</name>
    <message>
        <source>Cracked hashes</source>
        <translation>已破解的雜湊</translation>
    </message>
    <message>
        <source>&amp;Statistics…</source>
        <translation>統計資料(&amp;S)…</translation>
    </message>
    <message>
        <source>Show aggregate password statistics for the visible results.</source>
        <translation>顯示可見結果的彙總密碼統計資料。</translation>
    </message>
    <message>
        <source>&amp;Export…</source>
        <translation>匯出(&amp;E)…</translation>
    </message>
    <message>
        <source>Export the visible results as CSV, TSV or JSON.</source>
        <translation>將可見結果匯出為 CSV、TSV 或 JSON。</translation>
    </message>
    <message>
        <source>Close the dialog.</source>
        <translation>關閉對話框。</translation>
    </message>
    <message>
        <source>Username</source>
        <translation>使用者名稱</translation>
    </message>
    <message>
        <source>Filter hash or username (plaintext after Reveal)</source>
        <translation>篩選雜湊或使用者名稱（顯示明文後）</translation>
    </message>
    <message>
        <source>No cracked hashes for this input.</source>
        <translation>此輸入沒有已破解的雜湊。</translation>
    </message>
    <message>
        <source>Cl&amp;ose</source>
        <translation>關閉(&amp;O)</translation>
    </message>
    <message>
        <source>Cracked hashes — mode %1</source>
        <translation>已破解的雜湊 — 模式 %1</translation>
    </message>
    <message>
        <source>Potfile: hashcat’s default potfile. hashcat matches potfile entries by hash; the selected hash type narrows the search.</source>
        <translation>potfile：hashcat 的預設 potfile。hashcat 依雜湊比對 potfile 項目；所選雜湊類型會縮小搜尋範圍。</translation>
    </message>
    <message>
        <source>Potfile: %1. hashcat matches potfile entries by hash; the selected hash type narrows the search.</source>
        <translation>potfile：%1。hashcat 依雜湊比對 potfile 項目；所選雜湊類型會縮小搜尋範圍。</translation>
    </message>
    <message>
        <source>%1 of %2 cracked</source>
        <translation>已破解 %1 筆（共 %2 筆）</translation>
    </message>
    <message>
        <source>%1 cracked (remaining unknown)</source>
        <translation>已破解 %1 筆（剩餘數量未知）</translation>
    </message>
    <message>
        <source>Check canceled.</source>
        <translation>檢查已取消。</translation>
    </message>
    <message>
        <source>hashcat could not query the potfile.</source>
        <translation>hashcat 無法查詢 potfile。</translation>
    </message>
    <message>
        <source>1 unreadable result line skipped.</source>
        <translation>已略過 1 列無法讀取的結果。</translation>
    </message>
    <message>
        <source>%1 unreadable result lines skipped.</source>
        <translation>已略過 %1 列無法讀取的結果。</translation>
    </message>
    <message>
        <source> · %1 encrypted</source>
        <translation> · %1 筆加密</translation>
    </message>
    <message>
        <source> · includes a binary hash file</source>
        <translation> · 包含一個二進位雜湊檔案</translation>
    </message>
</context>
<context>
    <name>PotfileStatisticsDialog</name>
    <message>
        <source>Password statistics</source>
        <translation>密碼統計資料</translation>
    </message>
    <message>
        <source>Password length distribution</source>
        <translation>密碼長度分布</translation>
    </message>
    <message>
        <source>Length</source>
        <translation>長度</translation>
    </message>
    <message>
        <source>Passwords</source>
        <translation>密碼</translation>
    </message>
    <message>
        <source>Close the dialog.</source>
        <translation>關閉對話框。</translation>
    </message>
    <message>
        <source>1 entry</source>
        <translation>1 筆記錄</translation>
    </message>
    <message>
        <source>%1 entries</source>
        <translation>%1 筆記錄</translation>
    </message>
    <message>
        <source>1 password analyzed</source>
        <translation>已分析 1 個密碼</translation>
    </message>
    <message>
        <source>%1 passwords analyzed</source>
        <translation>已分析 %1 個密碼</translation>
    </message>
    <message>
        <source>1 duplicate line</source>
        <translation>1 列重複</translation>
    </message>
    <message>
        <source>%1 duplicate lines</source>
        <translation>%1 列重複</translation>
    </message>
    <message>
        <source>duplicate lines: unknown</source>
        <translation>重複列：未知</translation>
    </message>
    <message>
        <source>%1 · %2</source>
        <translation>%1 · %2</translation>
    </message>
    <message>
        <source>%1 empty · %2 encrypted · %3 · %4 unique plaintexts</source>
        <translation>%1 筆空 · %2 筆加密 · %3 · %4 個唯一明文</translation>
    </message>
    <message>
        <source>Length: —</source>
        <translation>長度：—</translation>
    </message>
    <message>
        <source>Length: min %1 · max %2 · average %3</source>
        <translation>長度：最小 %1 · 最大 %2 · 平均 %3</translation>
    </message>
    <message>
        <source>Based on the visible %1 of %2 entries.</source>
        <translation>基於可見記錄中的 %1 筆（共 %2 筆）。</translation>
    </message>
    <message>
        <source>No plaintext passwords to analyze.</source>
        <translation>沒有可分析的明文密碼。</translation>
    </message>
    <message>
        <source>Passwords containing:
lowercase: %1 (%2%)
uppercase: %3 (%4%)
digits: %5 (%6%)
symbols: %7 (%8%)
whitespace: %9 (%10%)
non-ASCII: %11 (%12%)</source>
        <translation>密碼中包含：
小寫字母：%1 (%2%)
大寫字母：%3 (%4%)
數字：%5 (%6%)
符號：%7 (%8%)
空白：%9 (%10%)
非 ASCII：%11 (%12%)</translation>
    </message>
    <message>
        <source>Password length in Unicode code points.</source>
        <translation>以 Unicode 碼點計算的密碼長度。</translation>
    </message>
    <message>
        <source>Number of passwords with this length.</source>
        <translation>此長度的密碼數量。</translation>
    </message>
    <message>
        <source>Cl&amp;ose</source>
        <translation>關閉(&amp;O)</translation>
    </message>
    <message>
        <source>Calculating statistics…</source>
        <translation>正在計算統計資料…</translation>
    </message>
</context>
<context>
    <name>PotfileTableView</name>
    <message>
        <source>Filter hash (plaintext after Reveal)</source>
        <translation>篩選雜湊（顯示明文後）</translation>
    </message>
    <message>
        <source>Plaintext is searched only after Reveal plaintexts is enabled.</source>
        <translation>只有在啟用「顯示明文」後才會搜尋明文。</translation>
    </message>
    <message>
        <source>&amp;Copy selected</source>
        <translation>複製所選(&amp;C)</translation>
    </message>
    <message>
        <source>Copy &amp;all</source>
        <translation>全部複製(&amp;A)</translation>
    </message>
    <message>
        <source>Reveal plaintexts to copy the real values.</source>
        <translation>顯示明文以複製真實值。</translation>
    </message>
    <message>
        <source>Re&amp;veal plaintexts</source>
        <translation>顯示明文</translation>
    </message>
    <message>
        <source>Show or mask plaintext values.</source>
        <translation>顯示或遮蓋明文值。</translation>
    </message>
    <message>
        <source>Hash</source>
        <translation>雜湊</translation>
    </message>
    <message>
        <source>Plaintext</source>
        <translation>明文</translation>
    </message>
    <message>
        <source>Copied 1 row</source>
        <translation>已複製 1 列</translation>
    </message>
    <message>
        <source>Copied %1 rows</source>
        <translation>已複製 %1 列</translation>
    </message>
    <message>
        <source>Copy selected rows</source>
        <translation>複製所選列</translation>
    </message>
    <message>
        <source>Potfile table</source>
        <translation>potfile 表格</translation>
    </message>
    <message>
        <source>Actions</source>
        <translation>動作</translation>
    </message>
    <message>
        <source>Hash or hash file name.</source>
        <translation>雜湊或雜湊檔案名稱。</translation>
    </message>
    <message>
        <source>Recovered plaintext; masked until Reveal plaintexts is enabled, except for empty and encrypted entries.</source>
        <translation>已復原的明文；在啟用「顯示明文」前會加以遮蓋，但空密碼與加密記錄除外。</translation>
    </message>
    <message>
        <source>Copies tab-separated rows. Encrypted rows copy the stored $HCENC$ token.</source>
        <translation>複製以 Tab 分隔的列。加密列複製儲存的 $HCENC$ 標記。</translation>
    </message>
    <message>
        <source>&amp;Hide plaintexts</source>
        <translation>隱藏明文</translation>
    </message>
    <message>
        <source>Binary hash file; hashcat reports the file name.</source>
        <translation>二進位雜湊檔案；hashcat 會回報檔案名稱。</translation>
    </message>
    <message>
        <source>No rows match the filter.</source>
        <translation>沒有符合篩選條件的列。</translation>
    </message>
    <message>
        <source>(encrypted)</source>
        <translation>（已加密）</translation>
    </message>
    <message>
        <source>(empty)</source>
        <translation>（空）</translation>
    </message>
    <message>
        <source>(file) %1</source>
        <translation>（檔案）%1</translation>
    </message>
</context>
<context>
    <name>SessionController</name>
    <message>
        <source>The session file could not be read, so the session was not restored.

%1</source>
        <translation>無法讀取工作階段檔案，因此未還原工作階段。

%1</translation>
    </message>
    <message>
        <source>Session warning</source>
        <translation>工作階段警告</translation>
    </message>
    <message>
        <source>The recovered session could not be moved to:
%1</source>
        <translation>無法將還原的工作階段移動到：
%1</translation>
    </message>
    <message>
        <source>Save failed</source>
        <translation>儲存失敗</translation>
    </message>
    <message>
        <source>The stored session file cannot be used, so this session was saved to:
%1

Move the old file aside to save to
%2 again.</source>
        <translation>無法使用已儲存的工作階段檔案，因此本次工作階段已儲存到：
%1

若要重新儲存到
%2，請移走舊檔案。</translation>
    </message>
    <message>
        <source>Session saved elsewhere</source>
        <translation>工作階段已儲存到其他位置</translation>
    </message>
</context>
<context>
    <name>SessionTransfer</name>
    <message>
        <source>The file was made by an older version of hashcat-gui (format version %1; this version reads format version %2).</source>
        <translation>該檔案由舊版 hashcat-gui 建立（格式版本 %1；此版本讀取格式版本 %2）。</translation>
    </message>
    <message>
        <source>The file holds sections this import does not use: %1.</source>
        <translation>該檔案包含此匯入未使用的區段：%1。</translation>
    </message>
    <message>
        <source>The file is in format version %1, but this version reads format version %2, so it was not applied. Update hashcat-gui to read it.</source>
        <translation>該檔案的格式版本為 %1，但此版本讀取的是格式版本 %2，因此未套用。請更新 hashcat-gui 以讀取該檔案。</translation>
    </message>
    <message>
        <source>The session file is in format version %1, but this version reads format version %2, so the session was not restored. The file was left as it is, so the session of this run is not stored either. Update hashcat-gui to read it.</source>
        <translation>工作階段檔案的格式版本為 %1，但此版本讀取的是格式版本 %2，因此未還原工作階段。檔案已保持原樣，因此本次執行的工作階段也不會被儲存。請更新 hashcat-gui 以讀取該檔案。</translation>
    </message>
</context>
<context>
    <name>SettingsDialog</name>
    <message>
        <source>Settings</source>
        <translation>設定</translation>
    </message>
    <message>
        <source>hashcat executable</source>
        <translation>hashcat 可執行檔</translation>
    </message>
    <message>
        <source>Not configured</source>
        <translation>未設定</translation>
    </message>
    <message>
        <source>hashcat</source>
        <translation>hashcat</translation>
    </message>
    <message>
        <source>hashcat &amp;path</source>
        <translation>hashcat 路徑(&amp;P)</translation>
    </message>
    <message>
        <source>Path to the hashcat executable, or a bare name such as hashcat to look up on PATH.</source>
        <translation>hashcat 可執行檔的路徑，或在 PATH 中尋找的簡單名稱（如 hashcat）。</translation>
    </message>
    <message>
        <source>Browse for the hashcat executable.</source>
        <translation>瀏覽選取 hashcat 可執行檔。</translation>
    </message>
    <message>
        <source>&amp;Terminal</source>
        <translation>終端機(&amp;T)</translation>
    </message>
    <message>
        <source>General</source>
        <translation>一般</translation>
    </message>
    <message>
        <source>&amp;Language</source>
        <translation>語言(&amp;L)</translation>
    </message>
    <message>
        <source>Interface language. Takes effect after a restart.</source>
        <translation>介面語言。重新啟動後生效。</translation>
    </message>
    <message>
        <source>The file the last session is stored in.</source>
        <translation>上次工作階段儲存到的檔案。</translation>
    </message>
    <message>
        <source>Open &amp;data folder</source>
        <translation>開啟資料目錄(&amp;D)</translation>
    </message>
    <message>
        <source>Open the folder the session is stored in.</source>
        <translation>開啟儲存工作階段的資料夾。</translation>
    </message>
    <message>
        <source>The file the settings are stored in.</source>
        <translation>設定儲存到的檔案。</translation>
    </message>
    <message>
        <source>&amp;Open folder</source>
        <translation>開啟資料夾(&amp;O)</translation>
    </message>
    <message>
        <source>Open the folder the settings are stored in.</source>
        <translation>開啟儲存設定的資料夾。</translation>
    </message>
    <message>
        <source>Not all color schemes are available on all platforms.</source>
        <translation>並非所有色彩配置在所有平台上都可用。</translation>
    </message>
    <message>
        <source>Sel&amp;ect…</source>
        <translation>選擇(&amp;E)…</translation>
    </message>
    <message>
        <source>Color sc&amp;heme</source>
        <translation>色彩配置(&amp;H)</translation>
    </message>
    <message>
        <source>&amp;Use short parameters</source>
        <translation>使用短參數(&amp;U)</translation>
    </message>
    <message>
        <source>Sho&amp;w the exact command in the terminal</source>
        <translation>在終端機中顯示確切命令(&amp;W)</translation>
    </message>
    <message>
        <source>Print the exact command hashcat receives in the launch terminal, so a mangled value is visible.</source>
        <translation>在啟動終端機中列印 hashcat 收到的確切命令，以便發現遭破壞的值。</translation>
    </message>
    <message>
        <source>Session and files</source>
        <translation>工作階段與檔案</translation>
    </message>
    <message>
        <source>Restore the session saved when the application last closed.</source>
        <translation>還原應用程式上次關閉時儲存的工作階段。</translation>
    </message>
    <message>
        <source>&amp;Restore the last session at startup</source>
        <translation>啟動時還原上次的工作階段(&amp;R)</translation>
    </message>
    <message>
        <source>Session f&amp;ile</source>
        <translation>工作階段檔案(&amp;I)</translation>
    </message>
    <message>
        <source>Settings &amp;file</source>
        <translation>設定檔案(&amp;F)</translation>
    </message>
    <message>
        <source>Download from %1</source>
        <translation>從 %1 下載</translation>
    </message>
    <message>
        <source>hashcat status</source>
        <translation>hashcat 狀態</translation>
    </message>
    <message>
        <source>Reports whether the hashcat executable above can be used.</source>
        <translation>說明上方的 hashcat 可執行檔是否可用。</translation>
    </message>
    <message>
        <source>Terminal status</source>
        <translation>終端機狀態</translation>
    </message>
    <message>
        <source>Reports whether the selected terminal can be started.</source>
        <translation>說明選取的終端機是否可以啟動。</translation>
    </message>
    <message>
        <source>The terminal hashcat is started in.</source>
        <translation>啟動 hashcat 所用的終端機。</translation>
    </message>
    <message>
        <source>Use the short option names (-m) instead of the long ones (--hash-type) in the command.</source>
        <translation>在命令中使用短選項名稱（-m）代替長選項名稱（--hash-type）。</translation>
    </message>
    <message>
        <source>Select a terminal</source>
        <translation>選擇終端機</translation>
    </message>
    <message>
        <source>System default</source>
        <translation>系統預設</translation>
    </message>
    <message>
        <source>Light</source>
        <translation>淺色</translation>
    </message>
    <message>
        <source>Dark</source>
        <translation>深色</translation>
    </message>
    <message>
        <source>The hashcat path “%1” was not found on this computer.</source>
        <translation>在此電腦上找不到 hashcat 路徑「%1」。</translation>
    </message>
    <message>
        <source>The color scheme “%1” is not offered and was not applied.</source>
        <translation>未提供色彩配置「%1」，未被套用。</translation>
    </message>
    <message>
        <source>The language “%1” is not offered and was not applied.</source>
        <translation>未提供語言「%1」，未被套用。</translation>
    </message>
    <message>
        <source>The configured terminal “%1” is not installed.</source>
        <translation>已設定的終端機「%1」未安裝。</translation>
    </message>
    <message>
        <source>Executable Files (*.exe *.bin hashcat);;All Files (*)</source>
        <translation>可執行檔 (*.exe *.bin hashcat);;所有檔案 (*)</translation>
    </message>
    <message>
        <source>Settings saved</source>
        <translation>設定已儲存</translation>
    </message>
    <message>
        <source>The old settings file was moved to:
%1</source>
        <translation>舊的設定檔案已移動到：
%1</translation>
    </message>
    <message>
        <source>No hashcat executable is configured; hashcat cannot be started.</source>
        <translation>尚未設定 hashcat 可執行檔，無法啟動 hashcat。</translation>
    </message>
    <message>
        <source>The terminal “%1” is not installed. It stays configured for when it becomes available.</source>
        <translation>終端機「%1」未安裝。此設定會保留，待其可用時再使用。</translation>
    </message>
    <message>
        <source>The configured hashcat executable was not found on this computer.</source>
        <translation>在此電腦上找不到已設定的 hashcat 可執行檔。</translation>
    </message>
    <message>
        <source>hashcat %1</source>
        <translation>hashcat %1</translation>
    </message>
    <message>
        <source>hashcat %1 is older than the verified minimum %2.</source>
        <translation>hashcat %1 比經驗證的最低版本 %2 舊。</translation>
    </message>
    <message>
        <source>Select the terminal hashcat is started in.</source>
        <translation>選擇用於啟動 hashcat 的終端機。</translation>
    </message>
    <message>
        <source>Select the hashcat executable</source>
        <translation>選擇 hashcat 可執行檔</translation>
    </message>
    <message>
        <source>Invalid file</source>
        <translation>無效的檔案</translation>
    </message>
    <message>
        <source>The selected file is not an executable.</source>
        <translation>所選檔案不是可執行檔。</translation>
    </message>
    <message>
        <source>Settings not saved</source>
        <translation>設定未儲存</translation>
    </message>
    <message>
        <source>Move the file aside and save these values? It is renamed, never deleted.</source>
        <translation>要將該檔案移開並儲存這些值嗎？檔案只會被重新命名，不會被刪除。</translation>
    </message>
    <message>
        <source>Move file aside and save</source>
        <translation>移開檔案並儲存</translation>
    </message>
    <message>
        <source>Keep file</source>
        <translation>保留檔案</translation>
    </message>
    <message>
        <source>Restart required</source>
        <translation>需要重新啟動</translation>
    </message>
    <message>
        <source>Restart hashcat-gui to apply the new language.</source>
        <translation>請重新啟動 hashcat-gui 以套用新語言。</translation>
    </message>
</context>
<context>
    <name>SettingsManager</name>
    <message>
        <source>The settings could not be written to “%1”. Check the file permissions.</source>
        <translation>無法將設定寫入「%1」。請檢查檔案權限。</translation>
    </message>
    <message>
        <source>The settings file “%1” is not in a readable format.</source>
        <translation>設定檔案「%1」的格式無法讀取。</translation>
    </message>
    <message>
        <source>The settings file could not be moved to “%1”.</source>
        <translation>無法將設定檔案移動到「%1」。</translation>
    </message>
</context>
<context>
    <name>ShortcutsDialog</name>
    <message>
        <source>Main window</source>
        <translation>主視窗</translation>
    </message>
    <message>
        <source>Keyboard shortcuts</source>
        <translation>鍵盤快速鍵</translation>
    </message>
    <message>
        <source>Action</source>
        <translation>動作</translation>
    </message>
    <message>
        <source>Shortcut</source>
        <translation>快速鍵</translation>
    </message>
    <message>
        <source>Other</source>
        <translation>其他</translation>
    </message>
    <message>
        <source>Command bar</source>
        <translation>命令列</translation>
    </message>
</context>
<context>
    <name>StateFile</name>
    <message>
        <source>The file is not valid JSON: %1</source>
        <translation>該檔案不是有效的 JSON：%1</translation>
    </message>
    <message>
        <source>The file does not contain a JSON object.</source>
        <translation>該檔案不包含 JSON 物件。</translation>
    </message>
    <message>
        <source>The file does not contain any sections.</source>
        <translation>該檔案不包含任何區段。</translation>
    </message>
    <message>
        <source>Could not open “%1” for writing: %2</source>
        <translation>無法開啟「%1」進行寫入：%2</translation>
    </message>
    <message>
        <source>The section names a version this build cannot understand.</source>
        <translation>該區段指明了此組建無法理解的版本。</translation>
    </message>
    <message>
        <source>Could not write to “%1”: %2</source>
        <translation>無法寫入「%1」：%2</translation>
    </message>
    <message>
        <source>Could not open “%1” for reading: %2</source>
        <translation>無法開啟「%1」進行讀取：%2</translation>
    </message>
    <message>
        <source>The file “%1” is too large to read.</source>
        <translation>檔案「%1」過大，無法讀取。</translation>
    </message>
    <message>
        <source>The file does not contain a “%1” section.</source>
        <translation>檔案中不包含「%1」區段。</translation>
    </message>
    <message>
        <source>The file does not contain a “%1” section; it holds %2.</source>
        <translation>檔案中不包含「%1」區段；其中包含 %2。</translation>
    </message>
    <message>
        <source>The “%1” section does not contain any values.</source>
        <translation>「%1」區段不包含任何值。</translation>
    </message>
    <message>
        <source>The “%1” section names a version that is not a number.</source>
        <translation>「%1」區段指定的版本不是數字。</translation>
    </message>
    <message>
        <source>%1 and %2</source>
        <translation>%1 和 %2</translation>
    </message>
    <message>
        <source>%1 and %2 more</source>
        <translation>%1 以及另外 %2 個</translation>
    </message>
    <message>
        <source>The file names values this version does not know, so they were not applied: %1.</source>
        <translation>該檔案包含此版本無法辨識的值，因此未套用：%1。</translation>
    </message>
    <message>
        <source>The file holds values of the wrong type, so they were not applied: %1.</source>
        <translation>該檔案包含類型錯誤的值，因此未套用：%1。</translation>
    </message>
    <message>
        <source>The file holds numbers outside their allowed range, so they were clamped: %1.</source>
        <translation>該檔案包含超出允許範圍的數字，因此已限制在範圍內：%1。</translation>
    </message>
    <message>
        <source>The file names selections this version does not offer, so the current selection was kept: %1.</source>
        <translation>該檔案指定了此版本未提供的選項，因此保留目前的選擇：%1。</translation>
    </message>
</context>
<context>
    <name>TerminalCatalog</name>
    <message>
        <source>No supported terminal was found. ptyxis is installed, but it changes “$” values before hashcat sees them, so it is not offered. Install another terminal; see the FAQ.</source>
        <translation>找不到支援的終端機。ptyxis 已安裝，但它會在 hashcat 看到之前修改「$」值，因此不予提供。請安裝其他終端機；請參閱常見問題。</translation>
    </message>
    <message>
        <source>No supported terminal was found on this system. hashcat-gui needs one to show the hashcat output.</source>
        <translation>此系統上找不到支援的終端機。hashcat-gui 需要終端機來顯示 hashcat 的輸出。</translation>
    </message>
</context>
<context>
    <name>UpdateChecker</name>
    <message>
        <source>GitHub answered with HTTP status %1: %2</source>
        <translation>GitHub 傳回了 HTTP 狀態 %1：%2</translation>
    </message>
    <message>
        <source>GitHub answered with HTTP status %1.</source>
        <translation>GitHub 傳回了 HTTP 狀態 %1。</translation>
    </message>
    <message>
        <source>The release information is too large.</source>
        <translation>發行資訊過大。</translation>
    </message>
    <message>
        <source>The release information is not valid JSON.</source>
        <translation>發行資訊不是有效的 JSON。</translation>
    </message>
    <message>
        <source>The release information does not name a version.</source>
        <translation>發行資訊中未指明版本。</translation>
    </message>
    <message>
        <source>The release version %1 is not a valid version number.</source>
        <translation>發行版本 %1 不是有效的版本號碼。</translation>
    </message>
    <message>
        <source>The installed version %1 is not a valid version number.</source>
        <translation>已安裝的版本 %1 不是有效的版本號碼。</translation>
    </message>
</context>
</TS>
