/* script.js — Frontend utilities for WeDeliver */

/* Mobile nav toggle */
function toggleNav() {
    const links = document.querySelector('.nav-links');
    if (links) links.classList.toggle('active');
}

/* Auto-dismiss flash messages after 5 seconds */
document.addEventListener('DOMContentLoaded', function () {
    const flashes = document.querySelectorAll('.flash-message');
    flashes.forEach(function (flash) {
        setTimeout(function () {
            flash.style.opacity = '0';
            flash.style.transform = 'translateY(-10px)';
            setTimeout(function () { flash.remove(); }, 300);
        }, 5000);
    });
});
