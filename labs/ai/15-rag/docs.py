"""Given: the documents the assistant may answer from, and the questions to evaluate it on.

The documents are short internal pages of Cà phê Mây (opening hours, pre-orders, payment,
refunds, loyalty, allergies, delivery, jobs). Every question names the document that holds the
answer and a fact the answer must contain; four questions have no answer in the documents:
the assistant must say so instead of inventing one.
"""

DOCS = {
    "gio-mo-cua": """Giờ mở cửa. Tất cả cửa hàng Cà phê Mây mở cửa từ 6 giờ đến 22 giờ, kể cả thứ bảy và chủ nhật.
Ngày lễ và Tết, cửa hàng mở từ 8 giờ đến 20 giờ. Ngày 30 Tết và mùng 1 Tết cửa hàng nghỉ.
Cửa hàng Lê Lợi mở sớm hơn, từ 5 giờ 30, vì gần bến xe buýt.""",
    "dat-truoc": """Đặt trước qua app. Khách chọn món, chọn cửa hàng và chọn khung giờ lấy món 15 phút.
Đơn phải đặt trước giờ lấy ít nhất 15 phút. Mỗi khung giờ nhận tối đa 12 ly để quầy pha kịp.
Khi khung giờ đã đủ 12 ly, app ẩn khung giờ đó và gợi ý khung giờ khác gần nhất.
Món đặt trước được giữ ở kệ lấy món 10 phút sau giờ hẹn; quá 10 phút, món được bỏ và đơn tính là không đến lấy.""",
    "thanh-toan": """Thanh toán. Đơn đặt trước được thanh toán trong app bằng ví điện tử hoặc thẻ ngân hàng nội địa và quốc tế.
Cửa hàng không nhận tiền mặt cho đơn đặt trước. Mua tại quầy thì khách trả tiền mặt, thẻ hoặc quét mã QR.
Hoá đơn điện tử được gửi qua email nếu khách nhập mã số thuế trước khi thanh toán.""",
    "huy-hoan-tien": """Huỷ đơn và hoàn tiền. Khách huỷ đơn trong app miễn phí khi quán chưa bắt đầu làm món.
Khi barista đã bắt đầu làm món, đơn không huỷ được nữa. Nếu thanh toán lỗi mà tài khoản vẫn bị trừ tiền,
tiền được hoàn tự động trong 3 ngày làm việc. Tiền hoàn trả về đúng ví hoặc thẻ đã dùng để thanh toán.
Món làm sai hoặc bị đổ được làm lại miễn phí tại quầy.""",
    "thanh-vien": """Chương trình thành viên. Mỗi 10 000 đồng trong hoá đơn được tích 1 điểm Mây.
Đủ 100 điểm, khách đổi được một ly bất kỳ cỡ vừa. Điểm có hạn 12 tháng kể từ ngày tích.
Thành viên hạng Vàng, chi tiêu từ 3 triệu đồng mỗi năm, được giảm 10 phần trăm mọi đơn.""",
    "di-ung": """Dị ứng và thành phần. Cửa hàng dùng sữa bò, đậu nành, hạnh nhân và đậu phộng trong một số món.
Các món dùng chung dụng cụ pha chế nên không thể đảm bảo hoàn toàn không có dấu vết chất gây dị ứng.
Khách bị dị ứng nên báo nhân viên trước khi gọi món để được tư vấn. Bảng thành phần từng món có trong app, mục Chi tiết món.""",
    "giao-hang": """Giao hàng. Cà phê Mây giao hàng qua các ứng dụng đối tác trong bán kính 5 km quanh cửa hàng.
Phí giao hàng do ứng dụng đối tác tính. Đơn giao hàng không tích điểm Mây và không áp dụng giảm giá hạng Vàng.
Đá được đóng riêng để đồ uống không bị nhạt khi giao xa.""",
    "tuyen-dung": """Tuyển dụng. Cửa hàng tuyển barista bán thời gian, ca sáng từ 6 giờ đến 11 giờ hoặc ca tối từ 17 giờ đến 22 giờ.
Ứng viên từ 18 tuổi, không cần kinh nghiệm, được đào tạo hai tuần có lương.
Hồ sơ gửi qua mục Tuyển dụng trên trang web của Cà phê Mây.""",
}

QUESTIONS = [
    ("Chủ nhật quán mở cửa mấy giờ?", "gio-mo-cua", "6 giờ đến 22 giờ"),
    ("Ngày Tết cửa hàng có mở không?", "gio-mo-cua", "8 giờ đến 20 giờ"),
    ("Cửa hàng Lê Lợi mở cửa lúc mấy giờ?", "gio-mo-cua", "5 giờ 30"),
    ("Phải đặt trước giờ lấy bao nhiêu phút?", "dat-truoc", "ít nhất 15 phút"),
    ("Món đặt trước được giữ ở kệ bao lâu?", "dat-truoc", "10 phút"),
    ("Khung giờ đã đủ ly thì app làm gì?", "dat-truoc", "khung giờ khác"),
    ("Đơn đặt trước có trả bằng tiền mặt được không?", "thanh-toan", "không nhận tiền mặt"),
    ("Làm sao để nhận hoá đơn điện tử?", "thanh-toan", "mã số thuế"),
    ("Thanh toán lỗi nhưng bị trừ tiền thì bao lâu được hoàn?", "huy-hoan-tien", "3 ngày làm việc"),
    ("Barista đã làm món thì tôi huỷ đơn được không?", "huy-hoan-tien", "không huỷ được"),
    ("Bao nhiêu điểm thì đổi được một ly?", "thanh-vien", "100 điểm"),
    ("Điểm Mây có hạn bao lâu?", "thanh-vien", "12 tháng"),
    ("Món nào có đậu phộng, tôi bị dị ứng thì làm sao?", "di-ung", "báo nhân viên"),
    ("Đơn giao hàng có được tích điểm không?", "giao-hang", "không tích điểm"),
    ("Quán giao hàng trong bán kính bao xa?", "giao-hang", "5 km"),
    ("Làm barista ca tối mấy giờ?", "tuyen-dung", "17 giờ đến 22 giờ"),
    ("Quán có chỗ đậu xe ô tô không?", None, None),
    ("Wifi của quán mật khẩu là gì?", None, None),
    ("Quán có nhận tổ chức tiệc sinh nhật không?", None, None),
    ("Thành viên hạng Bạc được giảm bao nhiêu phần trăm?", None, None),
]

STOPWORDS = set("""
à ạ ai anh bao bị cho có của cái các chị đã đang để được gì hay hoặc khi không là làm lúc mà mấy nào
này nếu nhưng những ở quán ra rồi sao sẽ tôi thì trong từ và về với một nhiêu cũng bạn lâu nên
""".split())
