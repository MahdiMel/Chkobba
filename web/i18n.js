'use strict';
// Traductions : pour ajouter une langue (ex. Tounsi), copier un bloc et traduire les valeurs.
const I18N = {
  fr: {
    langName: 'Français', subtitle: 'Le jeu de cartes tunisien, en ligne', name: 'Votre nom', namePh: 'Invité',
    quick: 'Partie rapide', quickD: 'Affrontez un joueur en ligne (des bots complètent après {0} s)',
    practice: "S'entraîner contre l'ordinateur", create: 'Créer une table privée', join: 'Rejoindre', codePh: 'CODE',
    players: 'Joueurs', target: 'Points', level: 'Niveau', l1: 'Débutant', l2: 'Moyen', l3: 'Difficile', l4: 'Expert',
    p2: '2', p4: '4 (équipes)', online: 'joueur(s) en ligne', rules: 'Règles du jeu', close: 'Fermer',
    waiting: "En attente d'autres joueurs…", searching: 'Recherche d’un adversaire… l’ordinateur complète dans {0} s',
    tableCode: 'Code de la table (à partager)', copy: 'Copier', copied: 'Code copié', start: 'Lancer la partie',
    startHint: 'Les places vides seront jouées par l’ordinateur', leave: 'Quitter', leaveAsk: 'Quitter la partie ? Un bot jouera à votre place.',
    you: 'vous', bot: 'ordinateur', mate: 'partenaire', we: 'Nous', they: 'Eux', round: 'Manche', deck: 'Pioche',
    pts: 'pts', cardsN: 'cartes', chkN: 'chkobba',
    yourTurn: 'À vous de jouer', pickCard: 'Choisissez une carte (double-clic = jouer)', turnOf: 'Tour de {0}',
    drop: 'Poser {0} sur la table', take: 'Prendre',
    cutTitle: 'Carte de coupe', cutKeep: 'La garder en main', cutLay: 'La poser sur la table',
    cutDraws: '{0} tire la carte de coupe', cutKept: '{0} garde la carte en main', cutLaid: '{0} pose la carte sur la table',
    voidDeal: '3 cartes identiques : donne annulée, on redistribue', chkobba: 'CHKOBBA !',
    logPlay: '{0} joue {1}', logTake: 'et prend {0}', logDrop: '{0} pose {1}', logDeal: 'Nouvelle distribution', logRound: 'Manche {0}',
    lastTrick: 'Fin de manche : les cartes restantes vont à {0}',
    summary: 'Décompte de la manche', rCards: 'Cartes', rDiamonds: 'Carreaux', rSevens: 'Sept', rSixes: 'Six',
    karta: 'Karta', dineri: 'Dineri', bermila: 'Bermila', hayya: '7ayya', chkobbaPt: 'Chkobba', total: 'Total manche', scoreRow: 'Score',
    nextIn: 'Manche suivante dans {0} s', finalRound: 'Fin de partie…',
    win: 'Victoire !', lose: 'Défaite…', winD: 'Bravo, vous avez gagné la partie !', loseD: 'Partie perdue. La revanche ?',
    again: 'Rejouer', home: 'Accueil', chat: 'Message…',
    err_table_not_found: 'Table introuvable (vérifiez le code).', err_table_full: 'Cette table est complète.',
    err_table_started: 'La partie a déjà commencé.', err_server_full: 'Serveur plein, réessayez plus tard.',
    err_bad_request: 'Requête invalide.', err_illegal_move: 'Coup refusé par le serveur.', err_hello_required: 'Connexion en cours…',
    timeout: 'Temps écoulé : un coup a été joué pour vous', afk: 'Inactif : l’ordinateur joue à votre place',
    disconnected: 'Connexion perdue.', reload: 'Recharger', connecting: 'Connexion au serveur…',
    invited: 'Vous êtes invité à la table {0}', joinInvite: 'Rejoindre la table', skipInvite: 'Jouer autrement', copyLink: "Copier le lien d'invitation", linkCopied: "Lien d'invitation copié",
    faces: { 1: 'A', 8: 'D', 9: 'V', 10: 'R' },
    rulesText: `* 40 cartes. Valeurs : As = 1, 2 à 7, DAME = 8, VALET = 9, ROI = 10.
* 2 joueurs, ou 4 en équipes de 2 (partenaires face à face). Sens inverse des aiguilles d'une montre.
* Coupe : le joueur à droite du donneur tire une carte et la garde ou la pose sur la table. 3 cartes identiques sur la table = donne annulée.
* À votre tour, jouez UNE carte :
   - même valeur qu'une carte de la table : vous prenez les deux ;
   - ou somme de plusieurs cartes de la table : vous les prenez toutes ;
   - si une carte de même valeur est sur la table, la prise simple est OBLIGATOIRE ;
   - sinon la carte reste sur la table.
* CHKOBBA : vider la table = +1 point (jamais avec la toute dernière carte de la manche).
* Fin de manche : les cartes restantes vont au dernier qui a pris.
* Décompte : karta (plus de cartes), dineri (plus de carreaux), bermila (plus de 7, sinon plus de 6), 7ayya (7 de carreau), + chkobbas.
* On joue à 11, 21 ou 31 points.`
  },
  en: {
    langName: 'English', subtitle: 'The Tunisian card game, online', name: 'Your name', namePh: 'Guest',
    quick: 'Quick match', quickD: 'Play another online player (bots fill in after {0} s)',
    practice: 'Practice against the computer', create: 'Create a private table', join: 'Join', codePh: 'CODE',
    players: 'Players', target: 'Points', level: 'Level', l1: 'Beginner', l2: 'Medium', l3: 'Hard', l4: 'Expert',
    p2: '2', p4: '4 (teams)', online: 'player(s) online', rules: 'Rules', close: 'Close',
    waiting: 'Waiting for other players…', searching: 'Looking for an opponent… computer joins in {0} s',
    tableCode: 'Table code (share it)', copy: 'Copy', copied: 'Code copied', start: 'Start the game',
    startHint: 'Empty seats will be played by the computer', leave: 'Leave', leaveAsk: 'Leave the game? A bot will play for you.',
    you: 'you', bot: 'computer', mate: 'partner', we: 'Us', they: 'Them', round: 'Round', deck: 'Deck',
    pts: 'pts', cardsN: 'cards', chkN: 'chkobba',
    yourTurn: 'Your turn', pickCard: 'Pick a card (double-click = play)', turnOf: "{0}'s turn",
    drop: 'Lay {0} on the table', take: 'Take',
    cutTitle: 'Cut card', cutKeep: 'Keep it in hand', cutLay: 'Lay it on the table',
    cutDraws: '{0} draws the cut card', cutKept: '{0} keeps it in hand', cutLaid: '{0} lays it on the table',
    voidDeal: '3 cards of the same rank: void deal, redealing', chkobba: 'CHKOBBA!',
    logPlay: '{0} plays {1}', logTake: 'and takes {0}', logDrop: '{0} lays {1}', logDeal: 'New deal', logRound: 'Round {0}',
    lastTrick: 'End of round: remaining cards go to {0}',
    summary: 'Round count', rCards: 'Cards', rDiamonds: 'Diamonds', rSevens: 'Sevens', rSixes: 'Sixes',
    karta: 'Karta', dineri: 'Dineri', bermila: 'Bermila', hayya: '7ayya', chkobbaPt: 'Chkobba', total: 'Round total', scoreRow: 'Score',
    nextIn: 'Next round in {0} s', finalRound: 'Game over…',
    win: 'Victory!', lose: 'Defeat…', winD: 'Well done, you won the game!', loseD: 'Game lost. Rematch?',
    again: 'Play again', home: 'Home', chat: 'Message…',
    err_table_not_found: 'Table not found (check the code).', err_table_full: 'This table is full.',
    err_table_started: 'The game has already started.', err_server_full: 'Server full, try again later.',
    err_bad_request: 'Invalid request.', err_illegal_move: 'Move rejected by the server.', err_hello_required: 'Connecting…',
    timeout: 'Time is up: a move was played for you', afk: 'Inactive: the computer plays for you',
    disconnected: 'Connection lost.', reload: 'Reload', connecting: 'Connecting to the server…',
    invited: 'You are invited to table {0}', joinInvite: 'Join the table', skipInvite: 'Play something else', copyLink: 'Copy invitation link', linkCopied: 'Invitation link copied',
    faces: { 1: 'A', 8: 'Q', 9: 'J', 10: 'K' },
    rulesText: `* 40 cards. Values: Ace = 1, 2 to 7, QUEEN = 8, JACK = 9, KING = 10.
* 2 players, or 4 in teams of 2 (partners sit opposite). Play goes anticlockwise.
* Cut: the player to the dealer's right draws a card and keeps it or lays it on the table. 3 cards of the same rank on the table = void deal.
* On your turn, play ONE card:
   - same value as a table card: you take both;
   - or the sum of several table cards: you take them all;
   - if a card of the same value is on the table, the single capture is COMPULSORY;
   - otherwise the card stays on the table.
* CHKOBBA: clearing the table = +1 point (never with the very last card of the round).
* End of round: remaining cards go to the last player who captured.
* Count: karta (most cards), dineri (most diamonds), bermila (most sevens, else sixes), 7ayya (7 of diamonds), + chkobbas.
* Play to 11, 21 or 31 points.`
  },
  ar: {
    langName: 'العربية', subtitle: 'لعبة الكارطة التونسية أونلاين', name: 'اسمك', namePh: 'ضيف',
    quick: 'لعبة سريعة', quickD: 'العب ضد لاعب متصل (يكمل الكمبيوتر بعد {0} ث)',
    practice: 'تدرّب ضد الكمبيوتر', create: 'أنشئ طاولة خاصة', join: 'انضمّ', codePh: 'الرمز',
    players: 'اللاعبون', target: 'النقاط', level: 'المستوى', l1: 'مبتدئ', l2: 'متوسط', l3: 'صعب', l4: 'خبير',
    p2: '٢', p4: '٤ (فريقان)', online: 'لاعب متصل', rules: 'قوانين اللعبة', close: 'إغلاق',
    waiting: 'في انتظار لاعبين آخرين…', searching: 'البحث عن منافس… يكمل الكمبيوتر بعد {0} ث',
    tableCode: 'رمز الطاولة (شاركه)', copy: 'نسخ', copied: 'تم نسخ الرمز', start: 'ابدأ اللعب',
    startHint: 'المقاعد الفارغة يلعب بها الكمبيوتر', leave: 'مغادرة', leaveAsk: 'مغادرة اللعبة؟ سيلعب الكمبيوتر مكانك.',
    you: 'أنت', bot: 'كمبيوتر', mate: 'شريكك', we: 'نحن', they: 'هم', round: 'الجولة', deck: 'المتبقي',
    pts: 'نقاط', cardsN: 'أوراق', chkN: 'شكبة',
    yourTurn: 'دورك', pickCard: 'اختر ورقة (نقرتان = لعب)', turnOf: 'دور {0}',
    drop: 'ضع {0} على الطاولة', take: 'خذ',
    cutTitle: 'ورقة القطع', cutKeep: 'احتفظ بها', cutLay: 'ضعها على الطاولة',
    cutDraws: '{0} يسحب ورقة القطع', cutKept: '{0} احتفظ بالورقة', cutLaid: '{0} وضع الورقة على الطاولة',
    voidDeal: '٣ أوراق متشابهة: إعادة التوزيع', chkobba: 'شكبة !',
    logPlay: '{0} يلعب {1}', logTake: 'ويأخذ {0}', logDrop: '{0} يضع {1}', logDeal: 'توزيع جديد', logRound: 'الجولة {0}',
    lastTrick: 'نهاية الجولة: الأوراق المتبقية إلى {0}',
    summary: 'حساب الجولة', rCards: 'الأوراق', rDiamonds: 'الديناري', rSevens: 'السبعات', rSixes: 'الستات',
    karta: 'الكارطة', dineri: 'الديناري', bermila: 'البرميلة', hayya: 'الحيّة', chkobbaPt: 'الشكبة', total: 'مجموع الجولة', scoreRow: 'النتيجة',
    nextIn: 'الجولة القادمة بعد {0} ث', finalRound: 'نهاية المباراة…',
    win: 'مبروك !', lose: 'خسارة…', winD: 'ربحت المباراة، بالنجاح!', loseD: 'خسرت المباراة. تعاود؟',
    again: 'العب مجددا', home: 'الرئيسية', chat: 'رسالة…',
    err_table_not_found: 'الطاولة غير موجودة (تأكد من الرمز).', err_table_full: 'هذه الطاولة ممتلئة.',
    err_table_started: 'بدأت اللعبة بالفعل.', err_server_full: 'الخادم ممتلئ، حاول لاحقا.',
    err_bad_request: 'طلب غير صالح.', err_illegal_move: 'رفض الخادم هذه الحركة.', err_hello_required: 'جار الاتصال…',
    timeout: 'انتهى الوقت: لُعبت ورقة مكانك', afk: 'أنت غير نشط: الكمبيوتر يلعب مكانك',
    disconnected: 'انقطع الاتصال.', reload: 'إعادة التحميل', connecting: 'جار الاتصال بالخادم…',
    invited: 'أنت مدعو إلى الطاولة {0}', joinInvite: 'انضمّ إلى الطاولة', skipInvite: 'العب بطريقة أخرى', copyLink: 'نسخ رابط الدعوة', linkCopied: 'تم نسخ رابط الدعوة',
    faces: { 1: 'A', 8: 'Q', 9: 'J', 10: 'K' },
    rulesText: `* ٤٠ ورقة. القيم: الآس = ١، من ٢ إلى ٧، الدامة = ٨، الوالي = ٩، الرجل = ١٠.
* لاعبان، أو ٤ لاعبين في فريقين (الشريكان متقابلان). اللعب عكس عقارب الساعة.
* القطع: اللاعب على يمين الموزّع يسحب ورقة، يحتفظ بها أو يضعها على الطاولة. ٣ أوراق متشابهة على الطاولة = إعادة التوزيع.
* في دورك العب ورقة واحدة:
   - نفس قيمة ورقة على الطاولة: تأخذ الاثنتين؛
   - أو مجموع عدة أوراق على الطاولة: تأخذها كلها؛
   - إذا وُجدت ورقة بنفس القيمة فالأخذ المباشر إجباري؛
   - وإلا تبقى الورقة على الطاولة.
* الشكبة: إفراغ الطاولة = نقطة إضافية (ليس بآخر ورقة في الجولة).
* نهاية الجولة: الأوراق المتبقية لآخر من أخذ.
* الحساب: الكارطة (أكثر أوراق)، الديناري (أكثر ديناري)، البرميلة (أكثر سبعات وإلا الستات)، الحيّة (٧ ديناري)، + الشكبات.
* اللعب إلى ١١ أو ٢١ أو ٣١ نقطة.`
  }
};
