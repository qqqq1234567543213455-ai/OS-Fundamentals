using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Data;
using System.Drawing;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;

namespace приложуха
{
    public partial class first : Form
    {
        public first()
        {
            InitializeComponent();
        }

        private void button1_Click(object sender, EventArgs e)
        {
            /*Regex regex = new Regex(@"\d{12}");
            if (regex.Matches(textBox1.Text).Count > 0){
                MessageBox.Show("«Допустимы только буквы и цифры!»");
                textBox1.Text = "";
            }
            else */
            if (textBox1.Text.Length > 2 && textBox1.Text.Length < 12) {
                data.Value = new StringBuilder(textBox1.Text);
                second fm2 = new second();
                data.Value = new StringBuilder(textBox1.Text);
                this.Hide();
                fm2.ShowDialog();
                this.Close();
            }
        }
    }
}
